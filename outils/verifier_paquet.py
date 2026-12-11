#!/usr/bin/env python3
"""Contrôle le contenu source d'un dossier ou d'une archive ZIP de livraison.

Le contrôle est volontairement en liste blanche : seuls les fichiers du projet,
les ressources et la documentation sont admis. Il n'exécute jamais le contenu.
Compatible avec la bibliothèque standard de Python 3.8 ou plus récent.
"""

from __future__ import annotations

import argparse
import os
import re
import stat
import sys
import zipfile
from pathlib import Path, PurePosixPath
from typing import Iterable, List, Optional, Sequence, Tuple

ROOT_FILES = {
    ".clang-format",
    ".editorconfig",
    ".gitattributes",
    ".gitignore",
    "Cashflood.pro",
    "DEPENDANCES_PROFESSEUR.md",
    "LISEZ_MOI.md",
    "LISEZMOI.txt",
}
ROOT_DIRS = {"docs", "outils", "resources", "src", "tests"}
ALLOWED_SUFFIXES = {
    "docs": {".csv", ".docx", ".jpeg", ".jpg", ".md", ".pdf", ".png", ".py", ".svg", ".txt"},
    "outils": {".md", ".py", ".ps1", ".txt"},
    "resources": {".ico", ".png", ".qrc", ".svg"},
    "src": {".cpp", ".h", ".md", ".pri", ".pro", ".qrc", ".svg", ".txt", ".ui"},
    "tests": {".cpp", ".h", ".md", ".pri", ".pro", ".py", ".txt"},
}
BLOCKED_DIRS = {
    ".git", ".svn", ".hg", "build", "debug", "release", "__pycache__",
    "node_modules", ".venv", "venv", "target", "dist", "out",
}
BLOCKED_SUFFIXES = {
    ".a", ".app", ".db", ".db-journal", ".db-shm", ".db-wal", ".dll",
    ".dylib", ".exe", ".ilk", ".lib", ".o", ".obj", ".pdb", ".pyc",
    ".so", ".sqlite", ".sqlite-journal", ".sqlite-shm", ".sqlite-wal",
    ".sqlite2", ".sqlite3", ".sqlite3-journal", ".sqlite3-shm",
    ".sqlite3-wal", ".db3", ".s3db", ".sl3", ".sqlitedb",
    ".user", ".diff", ".patch",
}
BLOCKED_NAMES = {"makefile", "makefile.debug", "makefile.release", "installer_qt.sh"}
REQUIRED_FILES = {
    "Cashflood.pro", "DEPENDANCES_PROFESSEUR.md", "LISEZ_MOI.md",
    "resources/cashflood.ico", "src/main.cpp", "tests/tests.pro",
}
DRIVE_PREFIX = re.compile(r"^[A-Za-z]:")
SQLITE_HEADER = bytes.fromhex("53514c69746520666f726d6174203300")


class PackageError(Exception):
    """Le dossier ou l'archive contient un élément interdit ou hors liste blanche."""


def _is_sqlite_database(path: Path) -> bool:
    """Repère aussi une base SQLite renommée avec une extension autorisée."""
    try:
        with path.open("rb") as stream:
            return stream.read(len(SQLITE_HEADER)) == SQLITE_HEADER
    except OSError:
        return False


def _is_blocked(parts: Sequence[str], name: str) -> Optional[str]:
    folded_parts = [part.casefold() for part in parts]
    folded_name = name.casefold()
    if (any(part in BLOCKED_DIRS or part.startswith("build-") for part in folded_parts)
            or folded_name in BLOCKED_DIRS or folded_name.startswith("build-")):
        return "répertoire de contrôle ou de compilation"
    if folded_name == ".git" or folded_name in BLOCKED_NAMES:
        return "fichier ou répertoire interdit"
    if folded_name.endswith(".pro.user") or ".pro.user." in folded_name:
        return "configuration locale Qt Creator (.pro.user)"
    suffixes = {suffix.casefold() for suffix in BLOCKED_SUFFIXES}
    if any(folded_name.endswith(suffix) for suffix in suffixes):
        return "binaire, base SQLite, patch ou fichier local"
    if folded_name.startswith("makefile"):
        return "Makefile généré"
    return None


def _validate_relative(relative: str, is_dir: bool = False) -> Optional[str]:
    """Retourne une raison de rejet, ou None si le chemin respecte la liste blanche."""
    normalized = relative.replace("\\", "/")
    path = PurePosixPath(normalized)
    if not normalized or path.is_absolute() or DRIVE_PREFIX.match(normalized):
        return "chemin absolu"
    if any(part in ("", ".", "..") for part in normalized.split("/")):
        return "chemin non sûr (segment vide, . ou ..)"
    parts = list(path.parts)
    for index, part in enumerate(parts):
        reason = _is_blocked(parts[:index], part)
        if reason:
            return reason

    if not parts:
        return "chemin vide"
    root = parts[0]
    if len(parts) == 1:
        if is_dir:
            if root not in ROOT_DIRS:
                return "répertoire racine hors liste blanche"
        elif root not in ROOT_FILES:
            return "fichier racine hors liste blanche"
        return None
    if root not in ROOT_DIRS:
        return "chemin hors des répertoires autorisés"
    if parts[-1] == ".gitkeep":
        return None

    # Les archives contenant une autre archive ne sont pas inspectées récursivement.
    if root == "docs" and normalized.casefold() == "docs/lot1/lot1_refonte_design.zip":
        return "archive imbriquée à exclure du paquet"
    suffix = Path(parts[-1]).suffix.casefold()
    if not is_dir and suffix not in ALLOWED_SUFFIXES[root]:
        return "type de fichier hors liste blanche pour /%s/" % root
    return None


def _check_tree(root: Path) -> Tuple[int, List[str]]:
    errors: List[str] = []
    present = set()
    checked = 0
    if not root.is_dir():
        raise PackageError("le chemin fourni n'est pas un dossier")
    for current, directories, files in os.walk(str(root), topdown=True, followlinks=False):
        current_path = Path(current)
        relative_dir = current_path.relative_to(root)
        if relative_dir.parts:
            rel = relative_dir.as_posix()
            reason = _validate_relative(rel, is_dir=True)
            if reason:
                errors.append("%s — %s" % (rel, reason))
        kept_dirs = []
        for name in directories:
            candidate = current_path / name
            relative = candidate.relative_to(root).as_posix()
            if candidate.is_symlink():
                errors.append("%s — lien symbolique interdit" % relative)
                continue
            reason = _validate_relative(relative, is_dir=True)
            if reason:
                errors.append("%s/ — %s" % (relative, reason))
            else:
                kept_dirs.append(name)
        directories[:] = kept_dirs
        for name in files:
            candidate = current_path / name
            relative = candidate.relative_to(root).as_posix()
            checked += 1
            if candidate.is_symlink():
                errors.append("%s — lien symbolique interdit" % relative)
                continue
            reason = _validate_relative(relative)
            if reason:
                errors.append("%s — %s" % (relative, reason))
            elif _is_sqlite_database(candidate):
                errors.append("%s — contenu de base SQLite interdit" % relative)
            else:
                present.add(relative.casefold())
    missing = sorted(path for path in REQUIRED_FILES if path.casefold() not in present)
    errors.extend("%s — fichier obligatoire absent" % path for path in missing)
    return checked, errors


def _zip_members(archive: zipfile.ZipFile) -> Iterable[Tuple[str, bool, bool, zipfile.ZipInfo]]:
    infos = archive.infolist()
    names = [info.filename for info in infos]
    folded_names = [name.casefold() for name in names]
    if len(folded_names) != len(set(folded_names)):
        raise PackageError("l'archive contient des entrées ZIP dupliquées ou ambiguës sous Windows")

    # Un seul dossier enveloppe (par ex. Groupe_16/) est admis. Le contenu de
    # livraison est ensuite contrôlé comme s'il était à la racine de l'archive.
    file_names = [info.filename.rstrip("/") for info in infos if not info.is_dir()]
    first_parts = {name.split("/", 1)[0] for name in file_names if name}
    wrapper = None
    if len(first_parts) == 1:
        candidate = next(iter(first_parts))
        has_payload_below = any(name.startswith(candidate + "/") for name in file_names)
        only_wrapper_dirs = all(
            not info.is_dir() or info.filename.rstrip("/") == candidate
            or info.filename.startswith(candidate + "/")
            for info in infos
        )
        if has_payload_below and only_wrapper_dirs:
            wrapper = candidate

    for info in infos:
        raw = info.filename
        is_dir = info.is_dir() or raw.endswith("/")
        name = raw.rstrip("/") if is_dir else raw
        if wrapper and (name == wrapper or name.startswith(wrapper + "/")):
            name = name[len(wrapper):].lstrip("/")
            if not name:
                continue
        mode = (info.external_attr >> 16) & 0xFFFF
        is_symlink = stat.S_ISLNK(mode)
        yield name, is_dir, is_symlink, info


def _check_zip(path: Path) -> Tuple[int, List[str]]:
    errors: List[str] = []
    present = set()
    checked = 0
    try:
        with zipfile.ZipFile(str(path), "r") as archive:
            for name, is_dir, is_symlink, info in _zip_members(archive):
                if is_symlink:
                    errors.append("%s — lien symbolique interdit" % name)
                    continue
                checked += 1
                reason = _validate_relative(name, is_dir=is_dir)
                if reason:
                    errors.append("%s — %s" % (name, reason))
                elif not is_dir:
                    with archive.open(info, "r") as stream:
                        is_sqlite = stream.read(len(SQLITE_HEADER)) == SQLITE_HEADER
                    if is_sqlite:
                        errors.append("%s — contenu de base SQLite interdit" % name)
                    else:
                        present.add(name.casefold())
    except (OSError, zipfile.BadZipFile) as error:
        raise PackageError("archive ZIP illisible : %s" % error)
    missing = sorted(item for item in REQUIRED_FILES if item.casefold() not in present)
    errors.extend("%s — fichier obligatoire absent" % item for item in missing)
    return checked, errors


def check(path: Path) -> Tuple[int, List[str]]:
    if path.is_dir():
        return _check_tree(path)
    if path.is_file() and path.suffix.casefold() == ".zip":
        return _check_zip(path)
    raise PackageError("fournir un dossier candidat ou une archive .zip")


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Vérifie un dossier source ou un ZIP de livraison avec une liste blanche."
    )
    parser.add_argument("chemin", type=Path, help="dossier à livrer ou archive ZIP")
    args = parser.parse_args(argv)
    try:
        checked, errors = check(args.chemin)
    except PackageError as error:
        print("ERREUR : %s" % error, file=sys.stderr)
        return 2
    if errors:
        print("PAQUET REFUSÉ : %d élément(s) hors règles (analyse de %d élément(s))." % (len(errors), checked))
        for error in errors:
            print(" - %s" % error)
        return 1
    print("PAQUET ACCEPTÉ : %d élément(s) contrôlé(s)." % checked)
    return 0


if __name__ == "__main__":
    sys.exit(main())
