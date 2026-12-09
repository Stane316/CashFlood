#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# ----------------------------------------------------------------------------
# controle_qualite.py
# Rôle    : contrôle automatique des conventions (Dossier 03) et des exigences
#           transverses (Dossier 01, EX-Q1 à EX-Q6) du projet Ca$hfl00d.
# Module  : M9 (qualité)           Exigences : EX-Q1, EX-Q3, EX-Q4, EX-Q6
# Usage   : python controle_qualite.py [--racine DOSSIER] [--ignorer R1,R2] [--resume]
# Remarque: ne modifie AUCUN fichier ; ne dépend que de la bibliothèque standard
#           de Python 3. Code retour : 0 = aucune ERREUR, 1 = au moins une ERREUR.
#           Hors archive livrée (voir fiche M9).
# ----------------------------------------------------------------------------
import argparse
import io
import os
import re
import sys
LONGUEUR_MAX_LIGNE = 100        # Dossier 03, partie 3
LONGUEUR_MAX_FONCTION = 40      # Dossier 03, 2.4 règle 6
LONGUEUR_MIN_COMMENTAIRE = 8    # une fonction plus courte peut se passer de commentaire
NOMBRES_AUTORISES = {"0", "1", "2", "-1"}
EXTENSIONS_CODE = (".h", ".cpp")
DOSSIERS_IGNORES = {".git", "docs", "outils", "node_modules"}
# Préfixes des widgets (Dossier 03, 1.3) : classe Qt -> préfixe attendu dans le .ui.
PREFIXES_WIDGETS = {
    "QPushButton": ("bouton_",),
    "QLineEdit": ("champ_",),
    "QPlainTextEdit": ("zone_texte_",),
    "QTextEdit": ("zone_texte_",),
    "QComboBox": ("liste_deroulante_",),
    "QListWidget": ("liste_",),
    "QTableView": ("tableau_",),
    "QTableWidget": ("tableau_",),
    "QLabel": ("etiquette_",),
    "QDateEdit": ("selecteur_date_",),
    "QSpinBox": ("compteur_",),
    "QDoubleSpinBox": ("compteur_",),
    "QCheckBox": ("case_",),
    "QRadioButton": ("case_",),
    "QTabWidget": ("onglets_",),
    "QStackedWidget": ("pile_",),
}
PREFIXES_INTERDITS_CODE = ("label_", "btn_", "button_", "edit_", "line_", "combo_",
                           "table_", "spin_", "check_", "text_")
NOMS_PAR_DEFAUT = re.compile(
    r"^(pushButton|label|lineEdit|comboBox|listWidget|tableWidget|tableView|checkBox|"
    r"radioButton|spinBox|doubleSpinBox|dateEdit|textEdit|plainTextEdit|tabWidget|"
    r"stackedWidget|groupBox|frame|widget)(_\d+)?$")
# API plus récentes que Qt 5.12 / C++11 (Dossier 03, 4.2).
API_TROP_RECENTES = [
    (r"\bQt::SkipEmptyParts\b", "Qt::SkipEmptyParts (Qt 5.14) : utiliser QString::SkipEmptyParts"),
    (r"\bQt::KeepEmptyParts\b", "Qt::KeepEmptyParts (Qt 5.14) : utiliser QString::KeepEmptyParts"),
    (r"\bQt::endl\b", "Qt::endl (Qt 5.14) : utiliser endl"),
    (r"\bstartOfDay\s*\(", "startOfDay() (Qt 5.14) : utiliser QDateTime(date)"),
    (r"\bendOfDay\s*\(", "endOfDay() (Qt 5.14) : construire le QDateTime à la main"),
    (r"\bremoveIf\s*\(", "removeIf (Qt 6.1) : utiliser erase + std::remove_if"),
    (r"\bstd::make_unique\b", "std::make_unique (C++14) : utiliser std::unique_ptr<T>(new T(...))"),
    (r"\bstd::optional\b", "std::optional (C++17)"),
    (r"\bstd::variant\b", "std::variant (C++17)"),
    (r"\bstd::string_view\b", "std::string_view (C++17)"),
    (r"\bif\s+constexpr\b", "if constexpr (C++17)"),
    (r"\]\s*\(\s*(const\s+)?auto\b", "lambda avec paramètre auto (C++14)"),
    (r"\bQRandomGenerator\b", "QRandomGenerator (Qt 5.10) : vérifier la documentation 5.12"),
    (r"\bQ_FALLTHROUGH\b", "Q_FALLTHROUGH : vérifier la documentation 5.12"),
]
EXPLICATIONS = {
    "ENC-01": "fichier non UTF-8", "ENC-02": "marque BOM en tête de fichier",
    "ENC-03": "fins de ligne Windows (CRLF) : prévoir core.autocrlf",
    "FMT-01": "tabulation (4 espaces attendus)", "FMT-02": "ligne trop longue",
    "FMT-03": "espaces en fin de ligne", "FMT-04": "plus d'une ligne vide de suite",
    "FMT-05": "pas de saut de ligne en fin de fichier",
    "FMT-06": "if/for/while sans accolades", "FMT-07": "accolade ouvrante pas sur sa ligne",
    "PATH-01": "chemin absolu (EX-Q3)", "DBG-01": "qDebug / sortie console (Q-14)",
    "DBG-02": "A FAIRE / TODO / FIXME restant", "DBG-03": "code mis en commentaire",
    "OLD-01": "NULL ou 0 à la place de nullptr (Q-05)",
    "OLD-02": "ancienne syntaxe SIGNAL()/SLOT() (Q-07)",
    "QT512-01": "fonction trop récente pour Qt 5.12 / C++11",
    "GLOB-01": "using namespace dans un en-tête", "GLOB-02": "variable globale (Q-09, RT-13)",
    "GARDE-01": "garde d'inclusion absente ou mal nommée",
    "INC-01": "ordre des #include (propre, Qt, projet)",
    "NOM-01": "attribut privé sans préfixe m_", "NOM-02": "booléen mal nommé",
    "NOM-03": "constante pas en MAJUSCULES", "NOM-04": "valeur d'énumération pas en snake_case",
    "NOM-05": "nom de fichier différent de la classe", "NOM-06": "slot sans préfixe sur_ (relecture manuelle)",
    "NOM-07": "nom de widget (préfixe de type)",
    "COM-01": "classe sans commentaire", "COM-02": "fonction longue sans commentaire",
    "COM-03": "en-tête de fichier absent ou incomplet",
    "LEN-01": "fonction de plus de 40 lignes",
    "MAGIE-01": "nombre magique (Q-10)", "TR-01": "texte visible sans tr() (Q-08)",
    "Q-02": "explicit manquant (Q-03)", "Q-04": "override manquant",
    "SQL-01": "SQL ou QtSql dans l'interface (RT-01)", "SQL-02": "SQL non préparé (RT-05)",
    "COUCHE-01": "widget dans core (Q-16)", "COUCHE-02": "l'interface atteint un dépôt",
    "ARGENT-01": "double/float dans core (EX-Q4)", "EXIT-01": "exit/abort hors main (RT-08)",
    "PRI-01": "fichier absent des .pri/.pro (erreur de liaison)",
    "PRI-02": "fichier listé mais introuvable", "ARBRE-01": "fichier ou dossier interdit",
    "ARBRE-02": "fichier obligatoire absent", "ARBRE-03": ".gitignore incomplet",
    "STAND-01": "remplaçant de bac à sable (STAND-IN) resté dans le projet",
    "TEST-01": "nom de test fini par _data sans être un fournisseur",
    "TEST-02": "test sans aucune vérification", "TEST-03": "enregistrement du test (DECLARER_TEST / .moc ; sans objet si QTEST_MAIN)",
}
GITIGNORE_ATTENDU = ["*.pro.user", "build-*/", "Makefile*", "moc_*.cpp", "ui_*.h", "*.exe", "*.db"]
FICHIERS_OBLIGATOIRES = ["Cashflood.pro", "LISEZMOI.txt", ".gitignore"]
MOTIFS_INTERDITS = [
    (re.compile(r"^build-.*"), "dossier de compilation"),
    (re.compile(r".*\.pro\.user.*"), "fichier personnel de Qt Creator"),
    (re.compile(r"^moc_.*"), "fichier généré (moc)"), (re.compile(r"^ui_.*\.h$"), "fichier généré (uic)"),
    (re.compile(r"^qrc_.*\.cpp$"), "fichier généré (rcc)"), (re.compile(r"^Makefile.*"), "fichier généré"),
    (re.compile(r".*\.(exe|dll|o|obj|so|a)$"), "exécutable ou binaire"),
    (re.compile(r".*\.db$"), "base de données"), (re.compile(r"^banc$"), "banc d'essai à retirer"),
    (re.compile(r"^verif.*"), "projet de vérification (hors archive)"),
    (re.compile(r"^\.qmake\.stash$"), "fichier généré"),
]
class Constat(object):
    def __init__(self, regle, gravite, chemin, ligne, message):
        self.regle, self.gravite, self.chemin, self.ligne, self.message = \
            regle, gravite, chemin, ligne, message
class Fichier(object):
    """Un fichier source lu et découpé : texte brut, sans commentaires, sans chaînes."""
    def __init__(self, chemin_absolu, chemin_relatif):
        self.chemin = chemin_relatif
        self.nom = os.path.basename(chemin_relatif)
        self.est_test = chemin_relatif.startswith("tests/")
        self.est_core = chemin_relatif.startswith("src/core/")
        self.est_ui = chemin_relatif.startswith("src/ui/")
        with io.open(chemin_absolu, "rb") as f:
            octets = f.read()
        self.utf8_valide = True
        try:
            texte = octets.decode("utf-8")
        except UnicodeDecodeError:
            self.utf8_valide = False
            texte = octets.decode("latin-1")
        self.bom = texte.startswith(u"\ufeff")
        if self.bom:
            texte = texte[1:]
        self.crlf = "\r\n" in texte
        texte = texte.replace("\r\n", "\n")
        self.fin_de_ligne = texte.endswith("\n")
        self.brut = texte.split("\n")
        if self.fin_de_ligne:
            self.brut.pop()
        self.sans_com, self.code, self.com = self._decouper(texte)
        while len(self.code) < len(self.brut):
            self.sans_com.append(""); self.code.append(""); self.com.append("")
    @staticmethod
    def _decouper(texte):
        """Renvoie trois listes de lignes : sans commentaires, sans commentaires ni contenu de chaînes,et commentaires seuls."""
        sans_com, code, com = [], [], []
        a, b, c = [], [], []
        en_bloc = False
        i, n = 0, len(texte)
        while i < n:
            ch = texte[i]
            if ch == "\n":
                sans_com.append("".join(a)); code.append("".join(b)); com.append("".join(c))
                a, b, c = [], [], []
                i += 1
                continue
            if en_bloc:
                if texte.startswith("*/", i):
                    en_bloc = False; c.append("*/"); i += 2
                else:
                    c.append(ch); i += 1
                continue
            if texte.startswith("//", i):
                j = texte.find("\n", i)
                j = n if j == -1 else j
                c.append(texte[i:j]); i = j
                continue
            if texte.startswith("/*", i):
                en_bloc = True; c.append("/*"); i += 2
                continue
            if ch == '"' or ch == "'":
                j = i + 1
                while j < n and texte[j] != ch and texte[j] != "\n":
                    j += 2 if texte[j] == "\\" else 1
                fin = j + 1 if j < n and texte[j] == ch else j
                a.append(texte[i:fin]); b.append(ch + ch)
                i = fin
                continue
            a.append(ch); b.append(ch); i += 1
        if a or b or c:
            sans_com.append("".join(a)); code.append("".join(b)); com.append("".join(c))
        return sans_com, code, com
class Controleur(object):
    def __init__(self, racine, ignorer):
        self.racine = os.path.abspath(racine)
        self.ignorer = set(ignorer)
        self.constats = []
        self.supprimes = 0
    # ---------- utilitaires ----------
    def ajouter(self, fichier, indice, regle, gravite, message=None):
        if regle in self.ignorer:
            return
        chemin = fichier.chemin if isinstance(fichier, Fichier) else fichier
        if isinstance(fichier, Fichier) and indice is not None:
            for k in (indice, indice - 1):
                if 0 <= k < len(fichier.com) and re.search(
                        r"qualite:ignore\s+" + re.escape(regle) + r"\s+\S", fichier.com[k]):
                    self.supprimes += 1
                    return
        self.constats.append(Constat(regle, gravite, chemin,
                                     None if indice is None else indice + 1,
                                     message or EXPLICATIONS.get(regle, regle)))
    @staticmethod
    def est_interdit(nom):
        return any(motif.match(nom) for motif, _ in MOTIFS_INTERDITS)
    def lister_fichiers(self):
        resultat = []
        for dossier, sous_dossiers, noms in os.walk(self.racine):
            # Un dossier interdit (banc, verif…) est signalé une fois par ARBRE-01, sans le parcourir.
            sous_dossiers[:] = sorted(d for d in sous_dossiers
                                      if d not in DOSSIERS_IGNORES and not self.est_interdit(d))
            for nom in sorted(noms):
                absolu = os.path.join(dossier, nom)
                resultat.append((absolu, os.path.relpath(absolu, self.racine).replace(os.sep, "/")))
        return resultat
    # ---------- arbre du projet ----------
    def controler_arbre(self, tous):
        for dossier, sous_dossiers, noms in os.walk(self.racine):
            sous_dossiers[:] = sorted(d for d in sous_dossiers if d not in (".git", "docs", "outils"))
            interdits = [d for d in sous_dossiers if self.est_interdit(d)]
            for nom in list(sous_dossiers) + list(noms):
                for motif, raison in MOTIFS_INTERDITS:
                    if motif.match(nom):
                        rel = os.path.relpath(os.path.join(dossier, nom), self.racine).replace(os.sep, "/")
                        self.ajouter(rel, None, "ARBRE-01", "ERREUR", "%s : %s" % (rel, raison))
                        break
            sous_dossiers[:] = [d for d in sous_dossiers if d not in interdits]
        for nom in FICHIERS_OBLIGATOIRES:
            if not os.path.exists(os.path.join(self.racine, nom)):
                self.ajouter(nom, None, "ARBRE-02", "ERREUR", "%s est obligatoire" % nom)
        chemin_gi = os.path.join(self.racine, ".gitignore")
        if os.path.exists(chemin_gi):
            with io.open(chemin_gi, encoding="utf-8", errors="replace") as f:
                lignes = [x.strip() for x in f.read().split("\n")]
            for motif in GITIGNORE_ATTENDU:
                if motif not in lignes:
                    self.ajouter(".gitignore", None, "ARBRE-03", "AVERT", ".gitignore sans « %s »" % motif)
    def controler_projets(self, tous):
        """PRI-01 / PRI-02 : cohérence entre les fichiers présents et ceux listés par qmake."""
        projets = [(a, r) for a, r in tous if r.endswith((".pri", ".pro"))]
        listes = []
        for absolu, rel in projets:
            with io.open(absolu, encoding="utf-8", errors="replace") as f:
                texte = f.read()
            texte = "\n".join(l.split("#")[0] for l in texte.split("\n"))
            dossier = os.path.dirname(absolu)
            for m in re.finditer(r"\$\$PWD/([\w./+-]+\.(?:h|cpp|ui|pri|qrc))", texte):
                cible = os.path.normpath(os.path.join(dossier, m.group(1)))
                listes.append(cible)
                if not os.path.exists(cible):
                    self.ajouter(rel, None, "PRI-02", "ERREUR",
                                 "%s liste « %s » qui n'existe pas" % (rel, m.group(1)))
        listees = set(listes)
        for absolu, rel in tous:
            if rel.startswith("src/") and rel.endswith((".h", ".cpp", ".ui")):
                if os.path.normpath(absolu) not in listees:
                    self.ajouter(rel, None, "PRI-01", "ERREUR",
                                 "%s n'est listé dans aucun .pri/.pro" % rel)
    # ---------- règles par fichier ----------
    def controler_fichier(self, f):
        est_code = f.nom.endswith(EXTENSIONS_CODE)
        for i, c in enumerate(f.com):
            if re.search(r"STAND-IN|BAC A SABLE|BAC À SABLE", c, re.I):
                self.ajouter(f, i, "STAND-01", "ERREUR", "remplaçant de bac à sable : le remplacer par la vraie version du module")
                break
        if not f.utf8_valide:
            self.ajouter(f, None, "ENC-01", "ERREUR")
        if f.bom:
            self.ajouter(f, None, "ENC-02", "AVERT")
        if f.crlf:
            self.ajouter(f, None, "ENC-03", "AVERT")
        if f.brut and not f.fin_de_ligne:
            self.ajouter(f, len(f.brut) - 1, "FMT-05", "AVERT")
        vides = 0
        for i, ligne in enumerate(f.brut):
            if "\t" in ligne:
                self.ajouter(f, i, "FMT-01", "ERREUR")
            if len(ligne) > LONGUEUR_MAX_LIGNE and not f.nom.endswith(".ui"):
                self.ajouter(f, i, "FMT-02", "AVERT", "ligne de %d caractères (maximum %d)"
                             % (len(ligne), LONGUEUR_MAX_LIGNE))
            if ligne != ligne.rstrip():
                self.ajouter(f, i, "FMT-03", "AVERT")
            vides = vides + 1 if ligne.strip() == "" else 0
            if vides == 2:
                self.ajouter(f, i, "FMT-04", "AVERT")
            if re.search(r"(?<![A-Za-z])[A-Za-z]:[\\/]|/home/|/Users/", ligne):
                self.ajouter(f, i, "PATH-01", "ERREUR")
        if not est_code:
            if f.nom.endswith(".ui"):
                self.controler_ui(f)
            return
        self.controler_code(f)
    def controler_ui(self, f):
        texte = "\n".join(f.brut)
        for m in re.finditer(r'<widget class="(\w+)" name="(\w+)"', texte):
            classe, nom = m.group(1), m.group(2)
            ligne = texte[:m.start()].count("\n")
            if NOMS_PAR_DEFAUT.match(nom):
                self.ajouter(f, ligne, "NOM-07", "ERREUR", "« %s » est un nom par défaut de Designer" %
nom)
            elif classe in PREFIXES_WIDGETS and not nom.startswith(PREFIXES_WIDGETS[classe]):
                self.ajouter(f, ligne, "NOM-07", "ERREUR", "%s « %s » : préfixe attendu « %s »"
                             % (classe, nom, PREFIXES_WIDGETS[classe][0]))
    def controler_code(self, f):
        est_h = f.nom.endswith(".h")
        code, sc, com = f.code, f.sans_com, f.com
        # --- en-tête de fichier (Dossier 03, 2.5) ---
        debut = "\n".join(f.brut[:15])
        if not (re.search(r"R[ôo]le\s*:", debut) and re.search(r"Auteur\s*:", debut)):
            self.ajouter(f, 0, "COM-03", "ERREUR", "en-tête manquant : Rôle, Module, Auteur (Dossier 03, 2.5)")
        # --- garde d'inclusion ---
        if est_h:
            attendu = re.sub(r"[^A-Za-z0-9]", "_", f.nom).upper()
            garde = None
            for l in code:
                m = re.match(r"\s*#ifndef\s+(\w+)", l)
                if m:
                    garde = m.group(1)
                    break
            if garde != attendu:
                self.ajouter(f, 0, "GARDE-01", "ERREUR", "garde attendue : %s (trouvée : %s)" % (attendu,
garde))
        # --- ordre des include ---
        if not est_h:
            self.controler_include(f)
        pile = []           # pile des blocs : 'ns' | 'x'
        for i, l in enumerate(code):
            brut_sc = sc[i]
            s = l.strip()
            # commentaires
            c = com[i]
            if re.search(r"\b(A FAIRE|TODO|FIXME|XXX)\b", c):
                self.ajouter(f, i, "DBG-02", "ERREUR")
            if re.match(r"\s*//\s*([\w:.>\-\[\]]+\(.*\)\s*;|(if|for|while)\s*\(.*|[\w:.>\-]+\s*=\s*.+;|\}|\{)\s*$", c):
                self.ajouter(f, i, "DBG-03", "AVERT")
            # débogage
            if re.search(r"\bqDebug\b|\bstd::(cout|cerr)\b|\bprintf\s*\(", s):
                self.ajouter(f, i, "DBG-01", "ERREUR")
            if not f.est_test:
                if re.search(r"\b(exit|abort|qFatal)\s*\(", s) and f.nom != "main.cpp":
                    self.ajouter(f, i, "EXIT-01", "ERREUR")
            # anciennes syntaxes
            if re.search(r"\bNULL\b", s):
                self.ajouter(f, i, "OLD-01", "AVERT")
            if re.search(r"\b(SIGNAL|SLOT)\s*\(", s):
                self.ajouter(f, i, "OLD-02", "ERREUR")
            for motif, message in API_TROP_RECENTES:
                if re.search(motif, s):
                    self.ajouter(f, i, "QT512-01", "ERREUR", message)
            if re.match(r"\s*using\s+namespace\b", s):
                self.ajouter(f, i, "GLOB-01", "ERREUR" if est_h else "AVERT")
            # SQL / couches
            if f.est_ui or f.nom == "contexte_application.h":
                if re.search(r"\bQSql\w*|#include\s*<QtSql", s) or re.search(r"#include\s*<QSql", brut_sc):
                    self.ajouter(f, i, "SQL-01", "ERREUR")
                if re.search(r'"\s*(SELECT|INSERT INTO|UPDATE|DELETE FROM)\b', brut_sc, re.I):
                    self.ajouter(f, i, "SQL-01", "ERREUR")
                if re.search(r'#include\s*"core/donnees/(depot_\w+|gestionnaire_base)\.h"', brut_sc):
                    self.ajouter(f, i, "COUCHE-02", "ERREUR")
            if f.est_core:
                if re.search(r"#include\s*<(QtWidgets|QtGui|QWidget|QMessageBox|QDialog|QApplication|QPushButton|"
r"QLabel|QLineEdit|QComboBox|QTable\w*|QList(View|Widget)|QFrame|QLayout|QMenu\w*|"
                             r"QMainWindow|QAction|QStyle\w*|QFileDialog)>", brut_sc) or \
                   re.search(r'#include\s*"ui/', brut_sc):
                    self.ajouter(f, i, "COUCHE-01", "ERREUR")
                if re.search(r"\b(double|float)\b", s):
                    self.ajouter(f, i, "ARGENT-01", "AVERT")
            if not f.est_test and re.search(r'"[^"]*\b(SELECT|INSERT INTO|UPDATE|DELETE FROM)\b[^"]*"\s*(\+|\.arg\()', brut_sc, re.I) \
                    or re.search(r'\b(SELECT|INSERT INTO|DELETE FROM)\b[^;]*"\)\s*\.arg\(', brut_sc, re.I) \
                    or re.search(r"\b(exec|prepare)\s*\(\s*(QStringLiteral\()?\"[^\"]*\"\s*\+", brut_sc):
                self.ajouter(f, i, "SQL-02", "ERREUR")
            # constantes
            m = re.match(r"^(static\s+)?const\s+[\w:<>]+\s+(\w+)\s*=", l)
            if m and not re.match(r"^[A-Z][A-Z0-9_]*$", m.group(2)) and (l[0] != " " or "static" in l):
                self.ajouter(f, i, "NOM-03", "AVERT", "constante « %s » : MAJUSCULES_AVEC_TIRETS_BAS" %
m.group(2))
            m = re.match(r"^\s+static\s+const\s+[\w:<>]+\s+(\w+)\s*=", l)
            if m and not re.match(r"^[A-Z][A-Z0-9_]*$", m.group(1)):
                self.ajouter(f, i, "NOM-03", "AVERT", "constante « %s » : MAJUSCULES_AVEC_TIRETS_BAS" %
m.group(1))
            # booléens
            for m in re.finditer(r"\bbool\s+(\w+)\s*([=;,)\[])", s):
                nom = re.sub(r"^m_", "", m.group(1))
                if "operator" in s or "override" in s:
                    continue
                if nom in ("ok", "operator"):
                    continue
                if not re.match(r"^(est|a|peut|doit)_", nom) or re.match(r"^(est|a|peut|doit)_(pas|non)_",
nom):
                    self.ajouter(f, i, "NOM-02", "AVERT", "booléen « %s » : préfixe est_/a_/peut_/doit_, affirmatif" % nom)
            # tr()
            if not f.est_test and re.search(
r"\b(setText|setWindowTitle|setToolTip|setPlaceholderText|setStatusTip|setTitle|addItem|"
                    r"showMessage|setLabelText)\s*\(\s*(\"|QStringLiteral\(|QString\(\s*\")", brut_sc):
                if not re.search(r'\(\s*(QStringLiteral\()?\s*""', brut_sc):
                    self.ajouter(f, i, "TR-01", "AVERT")
            if not f.est_test and re.search(
                    r"QMessageBox::\w+\([^;]*,\s*(QStringLiteral\()?\"[^\"]+\"", brut_sc) \
                    and "tr(" not in brut_sc and "translate(" not in brut_sc:
                self.ajouter(f, i, "TR-01", "AVERT")
            # nombres magiques
            if not f.est_test and not est_h:
                self.controler_magie(f, i, l)
            # noms d'objets en code
            for m in re.finditer(r'setObjectName\(\s*(?:QStringLiteral\()?\s*"(\w+)"', brut_sc):
                if m.group(1).startswith(PREFIXES_INTERDITS_CODE):
                    self.ajouter(f, i, "NOM-07", "AVERT", "objet « %s » : préfixe de type du Dossier 03 (1.3)"
                                 % m.group(1))
        self.controler_accolades(f)
        self.controler_blocs(f)
        self.controler_globales(f)
        if est_h:
            self.controler_entete_classes(f)
        self.controler_enumerations(f)
        if f.est_test:
            self.controler_test(f)
    def controler_include(self, f):
        base = os.path.splitext(f.nom)[0]
        rang_precedent, premier = -1, True
        for i, l in enumerate(f.sans_com):
            m = re.match(r'\s*#include\s*([<"])([^>"]+)[>"]', l)
            if not m:
                if l.strip() and not l.strip().startswith("#") and not premier:
                    pass
                continue
            nom = m.group(2)
            if nom.endswith(".moc") or nom.startswith("ui_"):
                continue
            if m.group(1) == '"' and os.path.basename(nom) == base + ".h":
                rang = 0
            elif m.group(1) == "<":
                rang = 1
            else:
                rang = 2
            if rang < rang_precedent:
                self.ajouter(f, i, "INC-01", "AVERT", "#include « %s » mal placé : propre en-tête, puis Qt, puis projet" % nom)
            rang_precedent = max(rang_precedent, rang)
            premier = False
        # un .cpp qui a un .h doit l'inclure en premier
        chemin_h = os.path.join(self.racine, os.path.dirname(f.chemin), base + ".h")
        if os.path.exists(chemin_h) and not f.est_test:
            premiers = [re.match(r'\s*#include\s*[<"]([^>"]+)', l) for l in f.sans_com]
            premiers = [m.group(1) for m in premiers if m]
            if not premiers or os.path.basename(premiers[0]) != base + ".h":
                self.ajouter(f, 0, "INC-01", "AVERT", "%s doit inclure %s.h en premier" % (f.nom, base))
    def controler_magie(self, f, i, l):
        s = l.strip()
        if not s or s.startswith("#") or re.match(r"^(static\s+)?const\b", s) or s.startswith("enum") \
                or re.match(r"^case\b", s) or s.startswith("Q_"):
            return
        for m in re.finditer(r"(?<![\w.])(-?\d[\w.]*)", l):
            valeur = m.group(1)
            nu = re.sub(r"[uUlLfF]+$", "", valeur)
            if nu in NOMBRES_AUTORISES or not re.match(r"^-?\d", nu):
                continue
            # indice de tableau ou argument de arg(%1) : ignoré s'il est collé à [ ]
            debut = m.start()
            if debut > 0 and l[debut - 1] == "[":
                continue
            self.ajouter(f, i, "MAGIE-01", "AVERT", "nombre « %s » : constante nommée avec commentaire" %
valeur)
            break
    def controler_accolades(self, f):
        code = f.code
        for i, l in enumerate(code):
            s = l.strip()
            m = re.match(r"^(if|for|while|else\s+if)\b\s*\(", s)
            if m:
                debut = s.index("(")
                prof, fin = 0, None
                for k in range(debut, len(s)):
                    if s[k] == "(":
                        prof += 1
                    elif s[k] == ")":
                        prof -= 1
                        if prof == 0:
                            fin = k
                            break
                if fin is not None:
                    reste = s[fin + 1:].strip()
                    if reste and not reste.startswith("{") and reste != ";" and not reste.startswith("//"):
                        self.ajouter(f, i, "FMT-06", "ERREUR", "instruction sur la ligne du if/for/while : accolades obligatoires")
                    if reste.startswith("{") and len(reste) > 1:
                        pass
                    if reste == "":
                        suivante = self._ligne_suivante(code, i)
                        if suivante is not None and not suivante.strip().startswith("{") and \
                                not suivante.strip().startswith(("&&", "||", "?", ":")):
                            self.ajouter(f, i, "FMT-06", "ERREUR", "corps sans accolades")
                else:
                    pass
            elif re.match(r"^else\s*$", s):
                suivante = self._ligne_suivante(code, i)
                if suivante is not None and not suivante.strip().startswith(("{", "if")):
                    self.ajouter(f, i, "FMT-06", "ERREUR", "else sans accolades")
            elif re.match(r"^(class|struct)\s+\w+[^;{]*\{\s*$", s):
                self.ajouter(f, i, "FMT-07", "AVERT")
            elif re.match(r"^[\w:<>,*&~\s]+\([^;]*\)\s*(const)?\s*\{\s*$", l) and l[:1] not in (" ", "\t") \
                    and not l.startswith(("if", "for", "while", "switch")):
                self.ajouter(f, i, "FMT-07", "AVERT")
    @staticmethod
    def _ligne_suivante(code, i):
        for k in range(i + 1, len(code)):
            if code[k].strip():
                return code[k]
        return None
    def trouver_blocs(self, f):
        """Blocs de fonctions : (ligne_signature, ligne_ouvrante, ligne_fermante), indices à partir de 0."""
        code = f.code
        pile, blocs = [], []
        precedente = None
        for i, l in enumerate(code):
            s = l.strip()
            for ch in s:
                pass
            ouvertures = [m.start() for m in re.finditer(r"[{}]", l)]
            for pos in ouvertures:
                if l[pos] == "{":
                    type_bloc = "x"
                    if s == "{" and precedente is not None:
                        p = code[precedente].strip()
                        if re.match(r"^namespace\b", p):
                            type_bloc = "ns"
                        elif re.match(r"^(if|for|while|switch|else|do|try|catch|class|struct|enum|union|template)\b", p) \
                                or p.endswith(("=", "public:", "private:", "protected:")):
                            type_bloc = "x"
                        elif "(" in p or p.startswith((",", ":")) or re.search(r"\)\s*(const|override|noexcept)?\s*$", p):
                            type_bloc = "fonction"
                    elif re.match(r"^namespace\b", s) or re.match(r"^namespace\b.*\{$", s):
                        type_bloc = "ns"
                    if type_bloc == "fonction":
                        k = precedente
                        while k > 0 and code[k - 1].strip() and not code[k - 1].strip().endswith((";", "{",
"}", ":")) \
                                and not code[k - 1].strip().startswith("#") and "public" not in code[k -
1]:
                            k -= 1
                        pile.append((type_bloc, k, i))
                    else:
                        pile.append((type_bloc, i, i))
                else:
                    if pile:
                        t, sig, ouv = pile.pop()
                        if t == "fonction":
                            blocs.append((sig, ouv, i))
            if s:
                precedente = i
        return blocs
    def controler_blocs(self, f):
        if not f.nom.endswith(".cpp") and not f.nom.endswith(".h"):
            return
        for sig, ouv, fin in self.trouver_blocs(f):
            longueur = fin - ouv - 1
            if longueur > LONGUEUR_MAX_FONCTION:
                self.ajouter(f, sig, "LEN-01", "AVERT", "fonction de %d lignes (signal au-delà de %d)"
                             % (longueur, LONGUEUR_MAX_FONCTION))
            if f.est_test or longueur < LONGUEUR_MIN_COMMENTAIRE:
                continue
            a_commentaire = any(f.com[k].strip() for k in range(ouv, fin + 1))
            k = sig - 1
            while k >= 0 and not f.brut[k].strip():
                k -= 1
            if k >= 0 and f.com[k].strip():
                a_commentaire = True
            if not a_commentaire:
                self.ajouter(f, sig, "COM-02", "AVERT", "fonction de %d lignes sans aucun commentaire (le pourquoi)" % longueur)
    def controler_globales(self, f):
        pile = []
        precedente = None
        for i, l in enumerate(f.code):
            s = l.strip()
            prof = sum(1 for t in pile if t != "ns")
            if prof == 0 and s and not s.startswith("#") and f.nom.endswith(".cpp") or \
                    prof == 0 and s and not s.startswith("#") and f.nom.endswith(".h"):
                if s.endswith(";") and "(" not in s and ")" not in s and "{" not in s and "}" not in s \
                        and not re.match(r"^(class|struct|enum|using|typedef|namespace|template|friend|extern|"
                                         r"return|static_assert|Q_\w+)\b", s) \
                        and not re.match(r"^(static\s+)?(constexpr|const)\b", s) \
                        and re.match(r"^(static\s+)?[\w:<>,*&\s]+\s+[*&]?\w+(\s*=.*)?;$", s):
                    self.ajouter(f, i, "GLOB-02", "ERREUR")
            for ch_pos, ch in enumerate(l):
                if ch == "{":
                    estns = bool(re.match(r"^namespace\b", s))
                    if not estns and s == "{" and precedente is not None \
                            and re.match(r"^namespace\b", f.code[precedente].strip()):
                        estns = True
                    pile.append("ns" if estns else "x")
                elif ch == "}" and pile:
                    pile.pop()
            if s:
                precedente = i
    def controler_entete_classes(self, f):
        code = f.code
        pile = []         # entrées : [type, nom, acces]
        classes = set()
        precedente = None
        pending = None
        for i, l in enumerate(code):
            s = l.strip()
            m = re.match(r"^(class|struct)\s+(\w+)\b[^;]*$", s)
            if m and not s.endswith(";"):
                pending = (m.group(1), m.group(2), i)
                classes.add(m.group(2))
                # commentaire avant la classe
                k = i - 1
                while k >= 0 and not f.brut[k].strip():
                    k -= 1
                if not (k >= 0 and f.com[k].strip()):
                    self.ajouter(f, i, "COM-01", "AVERT", "%s %s sans commentaire (responsabilité, ce qu'elle ne fait pas)" % (m.group(1), m.group(2)))
            top = pile[-1] if pile else None
            if top and top[0] in ("class", "struct") and top[3]:
                acces = re.match(r"^(public|private|protected)\s*(slots)?\s*:|^(signals)\s*:", s)
                if acces:
                    if acces.group(3):
                        top[2] = "signals"
                    elif acces.group(2):
                        top[2] = acces.group(1) + " slots"
                    else:
                        top[2] = acces.group(1)
                    continue
                if re.match(r"^Q_OBJECT", s):
                    continue
                if top[2] in ("private slots", "public slots", "protected slots") and s.endswith(";") and "(" in s:
                    m2 = re.match(r"^void\s+(\w+)\s*\(", s)
                    pass
                if top[0] == "class" and top[2] == "private" and s.endswith(";") and "(" not in s and ")" not in s \
                        and not re.match(r"^(using|typedef|friend|enum|class|struct|static_assert|Q_\w+)\b", s):
                    m3 = re.search(r"(\w+)\s*(\[[^\]]*\])?\s*(=[^;]*)?;$", s)
                    if m3 and re.match(r"^(static\s+)?[\w:<>,*&\s]+[\s*&]\w+", s):
                        nom = m3.group(1)
                        if not (nom.startswith("m_") or re.match(r"^[A-Z][A-Z0-9_]*$", nom) or nom ==
"ui"):
                            self.ajouter(f, i, "NOM-01", "AVERT", "attribut privé « %s » : préfixe m_" %
nom)
                # explicit
                m4 = re.match(r"^(?!explicit)(\w+)\s*\((.*)\)\s*(:|;|\{|$)", s)
                if m4 and m4.group(1) == top[1] and "virtual" not in s:
                    params = self._separer_parametres(m4.group(2))
                    obligatoires = [p for p in params if "=" not in p]
                    if params and len(obligatoires) <= 1 and \
                            not re.search(r"const\s+%s\s*&|%s\s*&&" % (top[1], top[1]), m4.group(2)):
                        self.ajouter(f, i, "Q-02", "AVERT", "constructeur à un paramètre sans explicit")
                # override
                if re.search(r"\b(rowCount|columnCount|headerData|closeEvent|showEvent|resizeEvent|paintEvent|"
r"keyPressEvent|eventFilter|sizeHint|minimumSizeHint|accept|reject|done|flags|setData)\s*\(",
                             s) and s.endswith(";") and "override" not in s and "Q_" not in s \
                        and not re.search(r"\b(emit|return)\b|=\s*", s.split("(")[0]) \
                        and re.match(r"^(virtual\s+)?[\w:<>*&\s]+\s+\w+\s*\(", s) \
                        and top[0] == "class":
                    self.ajouter(f, i, "Q-04", "AVERT", "redéfinition probable sans override")
            for pos, ch in enumerate(l):
                if ch == "{":
                    if pending is not None:
                        defaut = "private" if pending[0] == "class" else "public"
                        pile.append([pending[0], pending[1], defaut, True])
                        pending = None
                    else:
                        pile.append(["x", "", "", False])
                elif ch == "}" and pile:
                    pile.pop()
            if s:
                precedente = i
        # nom de fichier / classe
        base = os.path.splitext(f.nom)[0]
        noms = set()
        for l in code:
            m = re.match(r"^\s*(class|struct)\s+(\w+)\b[^;]*$", l.strip())
            if m:
                noms.add(m.group(2))
            m = re.match(r"^\s*enum(\s+class)?\s+(\w+)", l.strip())
            if m:
                noms.add(m.group(2))
            m = re.match(r"^\s*namespace\s+(\w+)", l.strip())
            if m:
                noms.add(m.group(1))
        if noms and not any(self.snake(n) == base for n in noms):
            self.ajouter(f, 0, "NOM-05", "AVERT", "%s : aucune classe ne s'appelle %s" % (f.nom,
self.pascal(base)))
    @staticmethod
    def _separer_parametres(texte):
        prof, parts, courant = 0, [], ""
        for ch in texte:
            if ch in "<(":
                prof += 1
            elif ch in ">)":
                prof -= 1
            if ch == "," and prof == 0:
                parts.append(courant.strip()); courant = ""
            else:
                courant += ch
        if courant.strip():
            parts.append(courant.strip())
        return parts
    @staticmethod
    def snake(nom):
        return re.sub(r"(?<!^)(?=[A-Z])", "_", nom).lower()
    @staticmethod
    def pascal(nom):
        return "".join(x.capitalize() for x in nom.split("_"))
    def controler_enumerations(self, f):
        texte = "\n".join(f.code)
        for m in re.finditer(r"\benum\s+(class\s+)?\w+\s*(?::\s*\w+)?\s*\{([^}]*)\}", texte):
            ligne = texte[:m.start()].count("\n")
            est_scope = bool(m.group(1))
            for element in m.group(2).split(","):
                nom = element.split("=")[0].strip()
                if not nom:
                    continue
                if est_scope and not re.match(r"^[a-z][a-z0-9_]*$", nom):
                    self.ajouter(f, ligne, "NOM-04", "AVERT", "enum class : « %s » doit être en snake_case minuscule" % nom)
                if not est_scope and not re.match(r"^[A-Z][A-Z0-9_]*$", nom):
                    self.ajouter(f, ligne, "NOM-04", "AVERT", "enum simple (constantes entières) : « %s » doit être en MAJUSCULES" % nom)
    def controler_test(self, f):
        texte = "\n".join(f.code)
        noms = re.findall(r"\bvoid\s+(\w+)\s*\(\s*\)", texte)
        for nom in noms:
            if nom.endswith("_data") and nom[:-5] not in noms:
                self.ajouter(f, None, "TEST-01", "ERREUR", "« %s » ne sera jamais exécuté : aucun test « %s »" % (nom, nom[:-5]))
        if f.nom.startswith("test_") and f.nom.endswith(".cpp"):
            base = os.path.splitext(f.nom)[0]
            # Sprint 06 : un projet de test AUTONOME -- il porte son propre QTEST_MAIN -- n'a
            # pas de registre, donc rien a enregistrer. La regle ne vise que les fichiers
            # agreges par tests.pro, qui n'ont pas de main() a eux. Sans cette exception, les
            # sept projets a fenetre (theme, dock, icones, pastilles, deselection, mise en
            # page, ui) etaient signales a tort : c'etait l'erreur deja notee dans
            # docs/Lot1/D0_REFONTE_THEME.md, « a corriger dans le script ».
            autonome = "QTEST_MAIN" in texte
            if "DECLARER_TEST" not in texte and not autonome:
                self.ajouter(f, None, "TEST-03", "ERREUR", "%s : DECLARER_TEST(Classe) manquant" % f.nom)
            if '#include "%s.moc"' % base not in "\n".join(f.sans_com):
                self.ajouter(f, None, "TEST-03", "ERREUR", '%s : #include "%s.moc" manquant en fin de fichier' % (f.nom, base))
        for sig, ouv, fin in self.trouver_blocs(f):
            nom = re.search(r"(\w+)\s*\(\s*\)", f.code[ouv - 1] if ouv > 0 else "")
            if not nom:
                continue
            n = nom.group(1)
            if n in ("init", "cleanup", "initTestCase", "cleanupTestCase") or n.endswith("_data") or n[0].isupper():
                continue
            if n.startswith("~") or "private slots" in f.code[sig]:
                continue
            corps = "\n".join(f.code[ouv:fin + 1])
            if re.search(r"^\s*(void|bool|int|QString|PageEssaiBase|template)\b", f.code[sig].strip()) is None:
                continue
            if "void" in f.code[sig] and not re.search(r"\bQ(VERIFY2?|COMPARE|FAIL|SKIP|TEST|VERIFY_EXCEPTION_THROWN|TRY_VERIFY|TRY_COMPARE)\b", corps) \
                    and not re.search(r"\b(verifier|verifier_\w+|controler\w*|attendre\w*)\s*\(", corps) \
                    and not re.search(r"\bauto\s+\w+\s*=\s*\[", corps):
                self.ajouter(f, sig, "TEST-02", "AVERT", "test « %s » sans QVERIFY/QCOMPARE" % n)
def lancer(racine, ignorer, resume=False, sortie=sys.stdout):
    ctrl = Controleur(racine, ignorer)
    tous = ctrl.lister_fichiers()
    ctrl.controler_arbre(tous)
    ctrl.controler_projets(tous)
    fichiers = 0
    for absolu, rel in tous:
        if rel.startswith(("src/", "tests/")) or rel in ("Cashflood.pro",):
            if rel.endswith((".h", ".cpp", ".ui", ".pri", ".pro")):
                ctrl.controler_fichier(Fichier(absolu, rel))
                fichiers += 1
    ctrl.constats.sort(key=lambda c: (c.chemin, c.ligne or 0, c.regle))
    erreurs = sum(1 for c in ctrl.constats if c.gravite == "ERREUR")
    avert = sum(1 for c in ctrl.constats if c.gravite == "AVERT")
    if not resume:
        for c in ctrl.constats:
            lieu = c.chemin + (":%d" % c.ligne if c.ligne else "")
            sortie.write("%s: [%s] %s %s\n" % (lieu, c.gravite, c.regle, c.message))
    par_regle = {}
    for c in ctrl.constats:
        par_regle.setdefault((c.regle, c.gravite), 0)
        par_regle[(c.regle, c.gravite)] += 1
    sortie.write("\n--- Résumé par règle ---\n")
    for (regle, gravite), n in sorted(par_regle.items()):
        sortie.write("%-9s %-6s %4d  %s\n" % (regle, gravite, n, EXPLICATIONS.get(regle, "")))
    sortie.write("\n%d fichier(s) contrôlé(s) : %d ERREUR, %d AVERT, %d constat(s) justifié(s) par qualite:ignore.\n"
                 % (fichiers, erreurs, avert, ctrl.supprimes))
    return ctrl, (1 if erreurs else 0)
def main(argv=None):
    parseur = argparse.ArgumentParser(description="Contrôle qualité Ca$hfl00d (Dossier 03, EX-Q1 à EX-Q6).")
    dossier_script = os.path.dirname(os.path.abspath(__file__))
    parseur.add_argument("--racine", default=os.path.dirname(dossier_script),
                         help="racine du projet (par défaut : dossier parent de outils/)")
    parseur.add_argument("--ignorer", default="", help="règles à ne pas contrôler, séparées par des virgules")
    parseur.add_argument("--resume", action="store_true", help="n'affiche que le résumé par règle")
    args = parseur.parse_args(argv)
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    _, code = lancer(args.racine, [x for x in args.ignorer.split(",") if x], args.resume)
    return code
if __name__ == "__main__":
    sys.exit(main())
