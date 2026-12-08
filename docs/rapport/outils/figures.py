# -*- coding: utf-8 -*-
"""Figures du rapport final (Dossier 05) — Ca$hfl00d, Groupe 16.

Sorties PNG (200 dpi), utilisées à l'identique par le PDF et le DOCX.
Palette : encre #1F3A5F, accent #C7551F, gris #8A94A6, vert #2E7D5B, rouge #B3261E.
"""
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch, Rectangle
import os

ENCRE, ACCENT, GRIS = "#1F3A5F", "#C7551F", "#8A94A6"
VERT, ROUGE = "#2E7D5B", "#B3261E"
plt.rcParams.update({
    "font.family": "DejaVu Sans", "font.size": 9,
    "axes.edgecolor": GRIS, "axes.labelcolor": ENCRE, "text.color": ENCRE,
    "xtick.color": ENCRE, "ytick.color": ENCRE, "figure.facecolor": "white",
})


def _boite(ax, x, y, w, h, titre, sous="", fond="white", bord=ENCRE, tcouleur=None, fs=9.6):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.012,rounding_size=0.02",
                                linewidth=1.1, edgecolor=bord, facecolor=fond, zorder=2))
    ax.text(x + w / 2, y + h - 0.022, titre, ha="center", va="top", fontsize=fs,
            weight="bold", color=tcouleur or ENCRE, zorder=3)
    if sous:
        ax.text(x + w / 2, y + h - 0.062, sous, ha="center", va="top", fontsize=7.1,
                color="#44506B", zorder=3, linespacing=1.5)


def architecture(chemin):
    fig, ax = plt.subplots(figsize=(7.4, 4.6))
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis("off")
    couches = [
        (0.79, "INTERFACE  —  src/ui",
         "FenetrePrincipale · 5 pages · 9 dialogues · 3 modèles de vue · barre de filtres\n"
         "« l'utilisateur ne voit que cette couche »", "#E8EDF5"),
        (0.575, "SERVICES  —  src/core/services",
         "ServiceCompte · ServiceCategorie · ServiceTransaction · ServiceBudget\n"
         "ServiceDonnees · ServiceParametres  —  les règles, les messages, les refus", "#F6E9E0"),
        (0.36, "DONNÉES  —  src/core/donnees",
         "6 dépôts + GestionnaireBase (ouverture, schéma, protections, transactions SQL)\n"
         "« le dernier filet : contraintes, clés étrangères, unicité »", "#EDEFE9"),
        (0.145, "SQLITE  —  cashflood.db",
         "6 tables · 4 index · 9 catégories par défaut · chemin par QStandardPaths", "#E4E4E4"),
    ]
    for y, titre, sous, fond in couches:
        _boite(ax, 0.04, y, 0.70, 0.165, titre, sous, fond=fond)
    for y in (0.79, 0.575, 0.36):
        ax.add_patch(FancyArrowPatch((0.39, y - 0.004), (0.39, y - 0.052), arrowstyle="-|>",
                                     mutation_scale=12, color=ENCRE, lw=1.2, zorder=4))
    ax.add_patch(FancyBboxPatch((0.775, 0.145), 0.20, 0.81,
                                boxstyle="round,pad=0.012,rounding_size=0.02",
                                linewidth=1.0, edgecolor=GRIS, facecolor="#FAFAF7", zorder=2))
    ax.text(0.875, 0.925, "MODÈLE", ha="center", va="top", fontsize=8.6, weight="bold", color=ENCRE)
    ax.text(0.875, 0.875, "src/core/modele\n8 objets purs, sans\ninterface :\nCompte, Catégorie,\n"
                          "Transaction, Budget,\nRésultat,\nPériodeBudgetaire,\nProgressionBudget",
            ha="center", va="top", fontsize=6.8, color="#44506B", linespacing=1.6)
    ax.text(0.875, 0.36, "traverse les\ntrois couches :\nla même structure\nde données circule",
            ha="center", va="top", fontsize=6.4, color=GRIS, style="italic", linespacing=1.5)
    ax.text(0.02, 0.03, "Règle : aucune flèche ne remonte. L'interface n'écrit jamais en base ; "
                        "un service ne connaît aucune page.",
            fontsize=7.4, color=ACCENT, style="italic")
    fig.tight_layout(); fig.savefig(chemin, dpi=200, bbox_inches="tight"); plt.close(fig)


def schema_bdd(chemin):
    fig, ax = plt.subplots(figsize=(7.4, 4.3))
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis("off")

    def table(x, y_haut, w, nom, cols, note=""):
        h = 0.055 + len(cols) * 0.052 + (0.045 if note else 0)
        y = y_haut - h
        ax.add_patch(Rectangle((x, y), w, h, facecolor="white", edgecolor=ENCRE, lw=1.2, zorder=2))
        ax.add_patch(Rectangle((x, y + h - 0.055), w, 0.055, facecolor=ENCRE, edgecolor=ENCRE, zorder=3))
        ax.text(x + 0.014, y + h - 0.028, nom, color="white", fontsize=8.8, weight="bold",
                va="center", zorder=4)
        for i, c in enumerate(cols):
            ax.text(x + 0.014, y + h - 0.088 - i * 0.052, c, fontsize=7.0, va="center",
                    color=ACCENT if "*" in c else "#33415C", zorder=4)
            if "*" in c:
                ax.text(x + w - 0.014, y + h - 0.088 - i * 0.052, "clé", fontsize=5.8,
                        ha="right", color=ACCENT, va="center", zorder=4)
        if note:
            ax.text(x + 0.014, y + 0.016, note, fontsize=6.2, color=GRIS, style="italic", zorder=4)
        return (x, y, w, h)

    cpt = table(0.02, 0.92, 0.27, "comptes", ["id *", "nom  (unique)", "solde_initial", "ordre"])
    cat = table(0.02, 0.48, 0.28, "categories", ["id *", "nom  (unique)", "protegee  (Divers)"])
    tra = table(0.37, 0.80, 0.31, "transactions",
                ["id *", "compte_id → comptes", "categorie_id → categories",
                 "type  (revenu / dépense)", "montant  (entier > 0)", "date", "description"])
    bud = table(0.72, 0.92, 0.26, "budgets", ["id *", "nom", "montant  (> 0)"])
    bc = table(0.72, 0.62, 0.26, "budget_categories",
               ["budget_id → budgets *", "categorie_id → categories *",
                "clé primaire : le couple"], note="plusieurs catégories par budget")
    par = table(0.72, 0.32, 0.26, "parametres", ["cle *", "valeur"],
                note="ligne « jour_debut »")

    def fleche(a, b):
        ax.add_patch(FancyArrowPatch(a, b, arrowstyle="-|>", mutation_scale=10, color=GRIS,
                                     lw=1.1, connectionstyle="arc3,rad=0.12", zorder=1))

    fleche((0.29, 0.80), (0.37, 0.70))
    fleche((0.30, 0.38), (0.37, 0.53))
    fleche((0.85, 0.657), (0.85, 0.625))
    fleche((0.74, 0.345), (0.32, 0.265))
    ax.text(0.02, 0.99, "6 tables · 4 index · clés étrangères actives · montants en entiers "
                        "(franc CFA, sans centimes)", fontsize=7.8, color=ACCENT, style="italic")
    fig.tight_layout(); fig.savefig(chemin, dpi=200, bbox_inches="tight"); plt.close(fig)


def tests_et_recette(chemin):
    fig, axes = plt.subplots(1, 2, figsize=(7.4, 3.1), gridspec_kw={"width_ratios": [1, 1.12]})
    ax = axes[0]; ax.axis("off")
    ax.text(0.5, 0.97, "Les 423 tests", ha="center", fontsize=10, weight="bold", color=ENCRE)
    ax.text(0.5, 0.90, "tests/tests.pro  ·  sans fenêtre", ha="center", fontsize=7.6, color=GRIS)
    _boite(ax, 0.06, 0.60, 0.88, 0.23, "ce qu'ils prouvent",
           "un solde juste, une période juste,\nune réinitialisation atomique", fond="#EDEFE9")
    _boite(ax, 0.06, 0.31, 0.88, 0.23, "ce qu'ils ne voient pas",
           "un filtre jamais rafraîchi :\nla barre de filtres n'existe pas chez eux",
           fond="#F6E9E0", bord=ROUGE)
    _boite(ax, 0.06, 0.04, 0.88, 0.21, "vérité", "le calcul est juste", fond="#E8EDF5")
    ax = axes[1]; ax.axis("off")
    ax.text(0.5, 0.97, "La recette R-01 à R-26", ha="center", fontsize=10, weight="bold", color=ENCRE)
    ax.text(0.5, 0.90, "26 lignes · base neuve · souris et clavier", ha="center", fontsize=7.6, color=GRIS)
    _boite(ax, 0.04, 0.60, 0.92, 0.23, "23 PASS",
           "dont R-16 (réinitialisation avec sauvegarde)\net R-19 (sauvegarde en échec)",
           fond="#E7F1EA", bord=VERT)
    _boite(ax, 0.04, 0.31, 0.92, 0.23, "3 FAIL = 1 défaut",
           "DEF-FILTRES-01 : les listes de filtres\nne sont jamais rechargées",
           fond="#F6E9E0", bord=ROUGE)
    _boite(ax, 0.04, 0.04, 0.92, 0.21, "vérité",
           "le logiciel sert à quelque chose —\net il le fait presque partout", fond="#E8EDF5")
    fig.tight_layout(); fig.savefig(chemin, dpi=200, bbox_inches="tight"); plt.close(fig)


def couverture(chemin):
    blocs = ["EX-T", "EX-C", "EX-B", "EX-R", "EX-D", "EX-Q"]
    vals = [5, 5, 5, 3, 3, 6]
    cibles = [5, 5, 5, 4, 3, 6]
    fig, ax = plt.subplots(figsize=(7.0, 2.6))
    ax.bar(range(6), cibles, color="#E3E6EC", width=0.62, label="exigences du bloc", zorder=1)
    ax.bar(range(6), vals, color=[ENCRE] * 3 + [ACCENT] + [ENCRE] * 2, width=0.62,
           label="satisfaites", zorder=2)
    for i, (v, c) in enumerate(zip(vals, cibles)):
        ax.text(i, c + 0.15, "%d/%d" % (v, c), ha="center", fontsize=8.5, color=ENCRE, weight="bold")
    ax.set_xticks(range(6)); ax.set_xticklabels(blocs, fontsize=8.5)
    ax.set_ylim(0, 7.2); ax.set_yticks([])
    for cote in ("top", "right", "left"):
        ax.spines[cote].set_visible(False)
    ax.legend(frameon=False, fontsize=7.6, loc="upper right", ncol=2)
    ax.text(0.0, -0.24, "EX-R2 : le filtrage fonctionne, mais la liste des valeurs proposées reste figée "
                        "(DEF-FILTRES-01).", transform=ax.transAxes, fontsize=7,
            color=ACCENT, style="italic")
    fig.tight_layout(); fig.savefig(chemin, dpi=200, bbox_inches="tight"); plt.close(fig)


def calendrier(chemin):
    fig, ax = plt.subplots(figsize=(7.4, 2.4))
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis("off")
    ax.plot([0.03, 0.97], [0.52, 0.52], color=GRIS, lw=2, zorder=1)
    jalons = [
        (0.06, "22 nov", "G1 : architecture\net décisions validées", True),
        (0.26, "27 nov", "fiches M2 à M8 :\nle document, puis le code", True),
        (0.45, "02 déc", "audit du dépôt :\n430 ERREUR ramenées à 47", True),
        (0.63, "05 déc", "MVP gelé : 0 ERREUR,\n423 tests, 0 avertissement", True),
        (0.80, "07 déc", "recette R-01 à R-26 :\n23 PASS / 3 FAIL", True),
        (0.94, "11 déc", "remise finale", False),
    ]
    for x, d, t, fait in jalons:
        ax.plot([x], [0.52], "o", ms=11, color=ENCRE if fait else "white",
                markeredgecolor=ENCRE, markeredgewidth=1.6, zorder=3)
        ax.text(x, 0.62, d, ha="center", fontsize=8.5, weight="bold", color=ENCRE)
        ax.text(x, 0.40, t, ha="center", va="top", fontsize=6.8, color="#44506B", linespacing=1.35)
    ax.text(0.5, 0.04, "Le chemin critique n'a jamais bougé : chaque jalon ferme la porte du suivant.",
            ha="center", fontsize=7.4, color=ACCENT, style="italic")
    fig.tight_layout(); fig.savefig(chemin, dpi=200, bbox_inches="tight"); plt.close(fig)


SORTIES = [
    ("fig_architecture.png", architecture),
    ("fig_schema_bdd.png", schema_bdd),
    ("fig_tests_recette.png", tests_et_recette),
    ("fig_couverture.png", couverture),
    ("fig_calendrier.png", calendrier),
]


def generer(dossier):
    os.makedirs(dossier, exist_ok=True)
    faits = []
    for nom, f in SORTIES:
        p = os.path.join(dossier, nom)
        f(p)
        faits.append(p)
    return faits


if __name__ == "__main__":
    import sys
    cible = sys.argv[1] if len(sys.argv) > 1 else "/tmp/figures"
    for p in generer(cible):
        print(p, os.path.getsize(p) // 1024, "ko")
