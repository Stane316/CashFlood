# -*- coding: utf-8 -*-
"""Génère le rapport final (DOCX + PDF) et ses figures.

Usage :
    python3 generer.py <dossier_de_sortie> [<dossier_des_captures>]

Par défaut, les captures sont cherchées dans <dossier_de_sortie>/captures, puis dans
docs/recette/captures du dépôt.
"""
import os
import sys

import figures
import contenu_a
import contenu_b
import rendu


def _trouver_captures(dossier, candidats):
    for c in candidats:
        if os.path.isdir(c) and any(f.endswith(".png") for f in os.listdir(c)):
            return os.path.abspath(c)
    raise SystemExit("Captures introuvables. Cherché dans : %s" % ", ".join(candidats))


def main():
    sortie = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else ".")
    os.makedirs(sortie, exist_ok=True)
    dossier_fig = os.path.join(sortie, "figures")
    captures = _trouver_captures(sortie, [
        sys.argv[2] if len(sys.argv) > 2 else "",
        os.path.join(sortie, "captures"),
        os.path.join(sortie, "..", "recette", "captures"),
        os.path.join(sortie, "..", "..", "..", "docs", "recette", "captures"),
        "/tmp/cf/docs/recette/captures",
    ])

    print("figures   :", dossier_fig)
    print("captures  :", captures)
    figures.generer(dossier_fig)

    def fig(nom):
        return os.path.join(dossier_fig, nom)

    def cap(nom):
        chemin = os.path.join(captures, nom)
        if not os.path.exists(chemin):
            raise SystemExit("Capture manquante : %s" % chemin)
        return chemin

    blocs = contenu_a.blocs(fig, cap) + contenu_b.blocs(fig, cap)
    print("blocs     :", len(blocs))

    pdf = os.path.join(sortie, "RAPPORT_FINAL_CASHFLOOD_G16.pdf")
    docx = os.path.join(sortie, "RAPPORT_FINAL_CASHFLOOD_G16.docx")
    rendu.vers_pdf(blocs, pdf)
    print("pdf       :", pdf, os.path.getsize(pdf) // 1024, "ko")
    rendu.vers_docx(blocs, docx)
    print("docx      :", docx, os.path.getsize(docx) // 1024, "ko")


if __name__ == "__main__":
    main()
