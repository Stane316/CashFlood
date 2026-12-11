"""Tests unitaires du contrôle de dossier et d'archive de livraison."""

import tempfile
import unittest
import zipfile
from pathlib import Path

from outils.verifier_paquet import SQLITE_HEADER, check


class TestVerifierPaquet(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / "Cashflood.pro").write_text("TEMPLATE = app\n", encoding="utf-8")
        (self.root / "src").mkdir()
        (self.root / "src" / "main.cpp").write_text("int main() {}\n", encoding="utf-8")
        (self.root / "resources").mkdir()
        (self.root / "resources" / "cashflood.svg").write_text("<svg/>", encoding="utf-8")
        (self.root / "resources" / "cashflood.ico").write_bytes(b"icon")
        (self.root / "DEPENDANCES_PROFESSEUR.md").write_text("guide\n", encoding="utf-8")
        (self.root / "LISEZ_MOI.md").write_text("readme\n", encoding="utf-8")
        (self.root / "tests").mkdir()
        (self.root / "tests" / "tests.pro").write_text("TEMPLATE = app\n", encoding="utf-8")

    def tearDown(self):
        self.temp.cleanup()

    def test_dossier_propre_est_accepte(self):
        checked, errors = check(self.root)
        self.assertEqual(checked, 7)
        self.assertEqual(errors, [])

    def test_zip_propre_avec_dossier_enveloppe_est_accepte(self):
        archive = self.root / "livraison.zip"
        with zipfile.ZipFile(archive, "w") as output:
            output.writestr("Groupe_16/", "")
            output.writestr("Groupe_16/Cashflood.pro", "TEMPLATE = app\n")
            output.writestr("Groupe_16/DEPENDANCES_PROFESSEUR.md", "guide\n")
            output.writestr("Groupe_16/LISEZ_MOI.md", "readme\n")
            output.writestr("Groupe_16/src/main.cpp", "int main() {}\n")
            output.writestr("Groupe_16/tests/tests.pro", "TEMPLATE = app\n")
            output.writestr("Groupe_16/resources/cashflood.svg", "<svg/>")
            output.writestr("Groupe_16/resources/cashflood.ico", b"icon")
        checked, errors = check(archive)
        self.assertEqual(checked, 7)
        self.assertEqual(errors, [])

    def test_artifacts_interdits_dans_un_dossier(self):
        forbidden = (
            ".git/config", "build-release/Makefile", "src/build-debug/cache.txt",
            "invalid/.gitkeep", "Cashflood.pro.user",
            "src/Cashflood.exe", "src/Qt5Core.dll", "src/temp.o", "src/temp.obj",
            "resources/cashflood.db", "resources/cashflood.sqlite",
            "resources/cashflood.sqlite3", "resources/cashflood.db-wal",
            "docs/notes.patch", "outils/installer_qt.sh", "docs/notes.md.bak",
        )
        for relative in forbidden:
            with self.subTest(relative=relative):
                target = self.root / relative
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_text("artefact", encoding="utf-8")
                _, errors = check(self.root)
                self.assertTrue(errors, "le chemin interdit a été accepté: %s" % relative)
                target.unlink()
                # Retire les dossiers vides créés pour le cas courant.
                parent = target.parent
                while parent != self.root:
                    try:
                        parent.rmdir()
                    except OSError:
                        break
                    parent = parent.parent

    def test_chemin_de_traversee_dans_zip_est_refuse(self):
        archive = self.root / "traverse.zip"
        with zipfile.ZipFile(archive, "w") as output:
            output.writestr("Groupe_16/../../payload.exe", "not an executable")
        _, errors = check(archive)
        self.assertTrue(errors)

    def test_zip_refuse_un_lien_symbolique(self):
        archive = self.root / "symlink.zip"
        info = zipfile.ZipInfo("Groupe_16/src/alias")
        info.create_system = 3
        info.external_attr = (0o120777 << 16)
        with zipfile.ZipFile(archive, "w") as output:
            output.writestr(info, "../../outside")
        _, errors = check(archive)
        self.assertTrue(any("lien symbolique" in error for error in errors))

    def test_fichiers_obligatoires_sont_verifies(self):
        (self.root / "LISEZ_MOI.md").unlink()
        _, errors = check(self.root)
        self.assertTrue(any("LISEZ_MOI.md" in error for error in errors))

    def test_zip_refuse_un_executable_meme_dans_un_dossier_valide(self):
        archive = self.root / "binaire.zip"
        with zipfile.ZipFile(archive, "w") as output:
            output.writestr("Groupe_16/Cashflood.pro", "TEMPLATE = app")
            output.writestr("Groupe_16/src/Cashflood.exe", "MZ")
        _, errors = check(archive)
        self.assertTrue(any("Cashflood.exe" in error for error in errors))

    def test_type_inconnu_est_refuse_par_la_liste_blanche(self):
        target = self.root / "src" / "cache.bin"
        target.write_bytes(b"data")
        _, errors = check(self.root)
        self.assertTrue(any("liste blanche" in error for error in errors))

    def test_base_sqlite_renommee_est_refusee_dans_un_dossier(self):
        target = self.root / "docs" / "archive.md"
        target.parent.mkdir()
        target.write_bytes(SQLITE_HEADER + bytes(64))
        _, errors = check(self.root)
        self.assertTrue(any("contenu de base SQLite" in error for error in errors))

    def test_base_sqlite_renommee_est_refusee_dans_un_zip(self):
        archive = self.root / "sqlite-renommee.zip"
        with zipfile.ZipFile(archive, "w") as output:
            output.writestr("Groupe_16/docs/archive.md", SQLITE_HEADER + bytes(64))
        _, errors = check(archive)
        self.assertTrue(any("contenu de base SQLite" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
