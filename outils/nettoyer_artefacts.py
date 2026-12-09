#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# ----------------------------------------------------------------------------
# nettoyer_artefacts.py
# Rôle    : lister et supprimer les artefacts que qmake, Qt Creator et la recette laissent
#           dans l'arbre du projet — exactement ceux que la règle ARBRE-01 du contrôle
#           qualité signale (« fichier ou dossier interdit »).
# Module  : outils de développement (hors application)
# Auteur  : Stane            Date : 12/12/2026
# Remarque: le contrôle qualité lit le DISQUE, pas git. Cinq fichiers générés par un build
#           « dans l'arbre » (Makefile, Makefile.Debug, Makefile.Release, .qmake.stash,
#           Cashflood.pro.user) suffisent donc à faire apparaitre 5 ERREUR ARBRE-01 alors
#           que le dépôt est propre. Ce script les enlève, et REFUSE de toucher un fichier
#           suivi par git.
#
# Usage :
#   python outils/nettoyer_artefacts.py            # liste ce qui serait supprimé
#   python outils/nettoyer_artefacts.py --nettoyer # supprime
# ----------------------------------------------------------------------------
import io
import os
import re
import subprocess
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Les motifs de la règle ARBRE-01 (outils/controle_qualite.py, MOTIFS_INTERDITS), recopiés
# ici VOLONTAIREMENT : ce script doit pouvoir dire la même chose que le contrôle, et il ne
# peut pas importer un module dont le nom commence par une minuscule sans __init__.
MOTIFS = [
    (re.compile(r"^build-.*"), "dossier de compilation"),
    (re.compile(r".*\.pro\.user.*"), "fichier personnel de Qt Creator"),
    (re.compile(r"^moc_.*"), "fichier généré (moc)"),
    (re.compile(r"^ui_.*\.h$"), "fichier généré (uic)"),
    (re.compile(r"^qrc_.*\.cpp$"), "fichier généré (rcc)"),
    (re.compile(r"^Makefile.*"), "fichier généré"),
    (re.compile(r".*\.(exe|dll|o|obj|so|a)$"), "exécutable ou binaire"),
    (re.compile(r".*\.db$"), "base de données"),
    (re.compile(r"^banc$"), "banc d'essai à retirer"),
    (re.compile(r"^verif.*"), "projet de vérification"),
    (re.compile(r"^\.qmake\.stash$"), "fichier généré"),
]

# Les dossiers que le contrôle qualité ne parcourt jamais : inutile de les nettoyer, et
# surtout inutile de supprimer quoi que ce soit dans .git.
DOSSIERS_IGNORES = {".git", "docs", "outils", "node_modules"}


def suivis_par_git():
    """Les chemins suivis par git, pour ne jamais supprimer un fichier du dépôt."""
    try:
        sortie = subprocess.run(["git", "ls-files"], cwd=RACINE, capture_output=True)
    except OSError:
        return set()
    if sortie.returncode != 0:
        return set()
    return set(ligne.replace("\\", "/")
               for ligne in sortie.stdout.decode("utf-8", "replace").splitlines())


def raison(chemin):
    nom = os.path.basename(chemin.rstrip("/"))
    for motif, explication in MOTIFS:
        if motif.match(nom):
            return explication
    return None


def inventaire():
    trouves = []
    for dossier, sous_dossiers, noms in os.walk(RACINE):
        sous_dossiers[:] = sorted(d for d in sous_dossiers if d not in DOSSIERS_IGNORES)
        for nom in sorted(sous_dossiers) + sorted(noms):
            absolu = os.path.join(dossier, nom)
            explication = raison(absolu)
            if explication is not None:
                relatif = os.path.relpath(absolu, RACINE).replace(os.sep, "/")
                trouves.append((relatif, explication, os.path.isdir(absolu)))
        sous_dossiers[:] = [d for d in sous_dossiers if raison(d) is None]
    return trouves


def main(arguments):
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    nettoyer = "--nettoyer" in arguments
    trouves = inventaire()
    suivis = suivis_par_git()

    if not trouves:
        print("Aucun artefact : l'arbre est propre, le controle qualite peut tourner.")
        return 0

    print("%d artefact(s) dans l'arbre du projet :" % len(trouves))
    supprimes = 0
    refuses = 0
    for relatif, explication, est_dossier in trouves:
        suivi = any(f == relatif or f.startswith(relatif + "/") for f in suivis)
        if suivi:
            # Un fichier suivi par git n'est pas un artefact : c'est une erreur de motif, et
            # on ne la corrige pas en supprimant le fichier de quelqu'un.
            print("  REFUSE  %-45s (suivi par git : %s)" % (relatif, explication))
            refuses += 1
            continue
        if nettoyer:
            if est_dossier:
                import shutil
                shutil.rmtree(os.path.join(RACINE, relatif), ignore_errors=True)
            else:
                try:
                    os.remove(os.path.join(RACINE, relatif))
                except OSError as erreur:
                    print("  ECHEC   %-45s %s" % (relatif, erreur))
                    continue
            print("  SUPPRIME %-44s (%s)" % (relatif, explication))
            supprimes += 1
        else:
            print("  A RETIRER %-42s (%s)" % (relatif, explication))

    if not nettoyer:
        print("\nRien n'a ete supprime. Relancer avec --nettoyer pour le faire.")
    else:
        print("\n%d element(s) supprime(s), %d refuse(s)." % (supprimes, refuses))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
