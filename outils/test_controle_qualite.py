#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# ----------------------------------------------------------------------------
# test_controle_qualite.py
# Rôle    : tester LE SCRIPT de contrôle (« qui garde les gardiens ? ») : un petit projet
#           propre ne doit produire AUCUN constat, et chaque règle doit se déclencher sur
#           une faute volontaire.
# Module  : M9 (qualité)           Usage : python test_controle_qualite.py
# Auteur  : Stane
# ----------------------------------------------------------------------------
import io
import os
import shutil
import sys
import tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import controle_qualite as cq   # noqa: E402
ENTETE = (u"// ----------------------------------------------------------------------------\n"
          u"// %s\n// Rôle    : fichier d'essai.\n// Module  : M2        Exigences : EX-C1\n"
          u"// Auteur  : Test      Date : 01/12/2026\n"
          u"// ----------------------------------------------------------------------------\n")
def propre():
    """Un mini-projet sans aucun défaut."""
    return {
        "Cashflood.pro": u"QT += core\nINCLUDEPATH += $$PWD/src\ninclude($$PWD/src/core/core.pri)\n"
                         u"include($$PWD/src/ui/ui.pri)\nSOURCES += $$PWD/src/main.cpp\n",
        "LISEZMOI.txt": u"Compiler avec Qt Creator.\n",
        ".gitignore": u"\n".join(cq.GITIGNORE_ATTENDU) + u"\n",
        "src/core/core.pri": u"HEADERS += $$PWD/modele/compte.h\nSOURCES += $$PWD/modele/compte.cpp\n",
        "src/ui/ui.pri": u"HEADERS += $$PWD/fenetre.h\nSOURCES += $$PWD/fenetre.cpp\n"
                         u"FORMS += $$PWD/fenetre.ui\n",
        "src/ui/fenetre.ui": u'<ui><widget class="QPushButton" name="bouton_ok"/>'
                             u'<widget class="QLabel" name="etiquette_nom"/></ui>\n',
        "src/main.cpp": ENTETE % "main.cpp" + u"#include <QString>\n\nint main()\n{\n    return 0;\n}\n",
        "src/core/modele/compte.h": ENTETE % "compte.h" + (
            u"#ifndef COMPTE_H\n#define COMPTE_H\n\n#include <QString>\n\n"
            u"// Un compte financier. Ne contient aucune règle métier.\nclass Compte\n{\npublic:\n"
            u"    explicit Compte(int id);\n    bool est_vide() const;\n\nprivate:\n    int m_id;\n};\n\n"
            u"#endif // COMPTE_H\n"),
        "src/core/modele/compte.cpp": ENTETE % "compte.cpp" + (
            u"#include \"compte.h\"\n\nCompte::Compte(int id)\n    : m_id(id)\n{\n}\n\n"
            u"bool Compte::est_vide() const\n{\n    return m_id == 0;\n}\n"),
        "src/ui/fenetre.h": ENTETE % "fenetre.h" + (
            u"#ifndef FENETRE_H\n#define FENETRE_H\n\n#include <QWidget>\n\n"
            u"// Fenêtre d'essai.\nclass Fenetre : public QWidget\n{\n    Q_OBJECT\n\npublic:\n"
            u"    explicit Fenetre(QWidget *parent = nullptr);\n\nprivate slots:\n"
            u"    void sur_bouton_ok_clique();\n};\n\n#endif // FENETRE_H\n"),
        "src/ui/fenetre.cpp": ENTETE % "fenetre.cpp" + (
            u"#include \"fenetre.h\"\n\n#include <QLabel>\n\nFenetre::Fenetre(QWidget *parent)\n"
            u"    : QWidget(parent)\n{\n    QLabel *etiquette = new QLabel(tr(\"Bonjour\"), this);\n"
            u"    etiquette->setObjectName(QStringLiteral(\"etiquette_titre\"));\n}\n\n"
            u"void Fenetre::sur_bouton_ok_clique()\n{\n    close();\n}\n"),
        "tests/registre_tests.h": ENTETE % "registre_tests.h" + (
            u"#ifndef REGISTRE_TESTS_H\n#define REGISTRE_TESTS_H\n\nnamespace RegistreTests {\n}\n\n"
            u"#endif // REGISTRE_TESTS_H\n"),
        "tests/test_compte.cpp": ENTETE % "test_compte.cpp" + (
            u"#include <QtTest>\n\n#include \"registre_tests.h\"\n\n// Teste Compte.\n"
            u"class TestCompte : public QObject\n{\n    Q_OBJECT\n\nprivate slots:\n"
            u"    void un_compte_neuf_est_vide()\n    {\n        QVERIFY(true);\n    }\n};\n\n"
            u"DECLARER_TEST(TestCompte)\n#include \"test_compte.moc\"\n"),
    }
def ecrire(racine, fichiers):
    for chemin, contenu in fichiers.items():
        absolu = os.path.join(racine, chemin)
        if not os.path.isdir(os.path.dirname(absolu)):
            os.makedirs(os.path.dirname(absolu))
        mode = "wb" if isinstance(contenu, bytes) else "w"
        with io.open(absolu, mode, **({} if mode == "wb" else {"encoding": "utf-8", "newline": "\n"})) as f:
            f.write(contenu)
def regles_trouvees(modifs, supprimer=(), ajouter_dossiers=()):
    racine = tempfile.mkdtemp(prefix="ctrl_")
    try:
        fichiers = propre()
        for s in supprimer:
            fichiers.pop(s, None)
        fichiers.update(modifs)
        ecrire(racine, fichiers)
        for d in ajouter_dossiers:
            os.makedirs(os.path.join(racine, d))
        sortie = io.StringIO()
        ctrl, _ = cq.lancer(racine, [], resume=True, sortie=sortie)
        return set(c.regle for c in ctrl.constats), ctrl
    finally:
        shutil.rmtree(racine)
def dans(fichier, ancien, nouveau):
    """Variante du projet propre où `ancien` est remplacé par `nouveau` dans `fichier`."""
    contenu = propre()[fichier]
    assert ancien in contenu, (fichier, ancien)
    return {fichier: contenu.replace(ancien, nouveau, 1)}
def ajoute_a_la_fin(fichier, texte):
    return {fichier: propre()[fichier] + texte}
CAS = [
    ("ENC-01", {"src/core/modele/compte.cpp": propre()["src/core/modele/compte.cpp"].encode("latin-1")},
{}),
    ("ENC-02", {"src/main.cpp": u"\ufeff" + propre()["src/main.cpp"]}, {}),
    ("FMT-01", ajoute_a_la_fin("src/main.cpp", u"\tint x_tab = 0;\n"), {}),
    ("FMT-02", ajoute_a_la_fin("src/main.cpp", u"// " + u"x" * 120 + u"\n"), {}),
    ("FMT-03", dans("src/main.cpp", u"return 0;", u"return 0;  "), {}),
    ("FMT-04", ajoute_a_la_fin("src/main.cpp", u"\n\n\n// fin\n"), {}),
    ("FMT-05", {"src/main.cpp": propre()["src/main.cpp"].rstrip("\n")}, {}),
    ("FMT-06", dans("src/main.cpp", u"    return 0;\n", u"    if (true)\n        return 1;\n    return 0;\n"), {}),
    ("FMT-06", dans("src/main.cpp", u"    return 0;\n", u"    if (true) return 1;\n    return 0;\n"), {}),
    ("FMT-07", dans("src/core/modele/compte.h", u"class Compte\n{", u"class Compte {"), {}),
    ("PATH-01", ajoute_a_la_fin("src/main.cpp", u'// ouvrir C:/Users/stane/base.db\n'), {}),
    ("DBG-01", dans("src/main.cpp", u"    return 0;", u"    qDebug() << 1;\n    return 0;"), {}),
    ("DBG-02", ajoute_a_la_fin("src/main.cpp", u"// A FAIRE : plus tard\n"), {}),
    ("DBG-03", ajoute_a_la_fin("src/main.cpp", u"// compter(3);\n"), {}),
    ("OLD-01", dans("src/main.cpp", u"    return 0;", u"    void *p = NULL;\n    return 0;"), {}),
    ("OLD-02", dans("src/ui/fenetre.cpp", u"    etiquette->setObjectName", u"    connect(this, SIGNAL(x()), this, SLOT(y()));\n    etiquette->setObjectName"), {}),
    ("QT512-01", dans("src/main.cpp", u"    return 0;", u"    auto m = std::make_unique<int>(1);\n    return 0;"), {}),
    ("GLOB-01", dans("src/core/modele/compte.h", u"#include <QString>\n", u"#include <QString>\nusing namespace std;\n"), {}),
    ("GLOB-02", ajoute_a_la_fin("src/main.cpp", u"\nint compteur_global = 0;\n"), {}),
    ("GARDE-01", dans("src/core/modele/compte.h", u"COMPTE_H", u"MAUVAIS_H"), {}),
    ("INC-01", dans("src/ui/fenetre.cpp", u'#include "fenetre.h"\n\n#include <QLabel>\n',
                    u'#include <QLabel>\n\n#include "fenetre.h"\n'), {}),
    ("NOM-01", dans("src/core/modele/compte.h", u"    int m_id;", u"    int identifiant;"), {}),
    ("NOM-02", dans("src/main.cpp", u"    return 0;", u"    bool drapeau = true;\n    return 0;"), {}),
    ("NOM-03", ajoute_a_la_fin("src/main.cpp", u"\nconst int limite = 3;\n"), {}),
    ("NOM-04", ajoute_a_la_fin("src/core/modele/compte.h", u"enum class Type { Revenu, depense };\n"), {}),
    ("NOM-05", {"src/core/modele/compte.h": propre()["src/core/modele/compte.h"].replace(u"class Compte",
u"class Autre").replace(u"Compte(int", u"Autre(int")}, {}),
    ("NOM-07", {"src/ui/fenetre.ui": u'<ui><widget class="QPushButton" name="pushButton"/></ui>\n'}, {}),
    ("NOM-07", {"src/ui/fenetre.ui": u'<ui><widget class="QLabel" name="label_nom"/></ui>\n'}, {}),
    ("COM-01", dans("src/ui/fenetre.h", u"// Fenêtre d'essai.\n", u""), {}),
    ("COM-02", dans("src/ui/fenetre.cpp", u"void Fenetre::sur_bouton_ok_clique()\n{\n    close();\n}\n",
                    u"void Fenetre::sur_bouton_ok_clique()\n{\n" + u"    int a = 1;\n" * 9 + u"    close();\n}\n"), {}),
    ("COM-03", {"src/main.cpp": u"int main()\n{\n    return 0;\n}\n"}, {}),
    ("LEN-01", dans("src/ui/fenetre.cpp", u"void Fenetre::sur_bouton_ok_clique()\n{\n    close();\n}\n",
                    u"void Fenetre::sur_bouton_ok_clique()\n{\n    // pourquoi\n" + u"    int a = 1;\n" *
42 + u"}\n"), {}),
    ("MAGIE-01", dans("src/main.cpp", u"    return 0;", u"    int delai = 4200;\n    return 0;"), {}),
    ("TR-01", dans("src/ui/fenetre.cpp", u"    etiquette->setObjectName", u"    etiquette->setText(\"Bonjour\");\n    etiquette->setObjectName"), {}),
    ("Q-02", dans("src/core/modele/compte.h", u"explicit Compte(int id);", u"Compte(int id);"), {}),
    ("Q-04", dans("src/ui/fenetre.h", u"private slots:", u"protected:\n    void closeEvent(QCloseEvent *evenement);\n\nprivate slots:"), {}),
    ("SQL-01", dans("src/ui/fenetre.cpp", u"#include <QLabel>\n", u"#include <QLabel>\n#include <QSqlQuery>\n"), {}),
    ("SQL-02", dans("src/core/modele/compte.cpp", u"    return m_id == 0;",
                    u"    QString sql = \"SELECT * FROM comptes WHERE id = \" + QString::number(m_id);\n    return m_id == 0;"), {}),
    ("COUCHE-01", dans("src/core/modele/compte.h", u"#include <QString>\n", u"#include <QString>\n#include <QMessageBox>\n"), {}),
    ("COUCHE-02", dans("src/ui/fenetre.cpp", u"#include <QLabel>\n", u"#include <QLabel>\n\n#include \"core/donnees/depot_compte.h\"\n"), {}),
    ("ARGENT-01", dans("src/core/modele/compte.cpp", u"    return m_id == 0;", u"    double solde = 1.5;\n    return m_id == 0;"), {}),
    ("EXIT-01", dans("src/core/modele/compte.cpp", u"    return m_id == 0;", u"    exit(1);\n    return m_id == 0;"), {}),
    ("PRI-01", {"src/core/modele/oublie.cpp": ENTETE % "oublie.cpp" + u"int oublie()\n{\n    return 1;\n}\n"}, {}),
    ("PRI-02", dans("src/core/core.pri", u"SOURCES += $$PWD/modele/compte.cpp", u"SOURCES += $$PWD/modele/compte.cpp $$PWD/modele/fantome.cpp"), {}),
    ("ARBRE-01", {"build-Cashflood-Debug/Makefile": u"x\n"}, {}),
    ("ARBRE-01", {"Cashflood.pro.user": u"x\n"}, {}),
    ("ARBRE-02", {}, {"supprimer": ["LISEZMOI.txt"]}),
    ("ARBRE-03", {".gitignore": u"*.o\n"}, {}),
    ("STAND-01", dans("src/main.cpp", u"#include <QString>", u"// STAND-IN BAC A SABLE\n#include <QString>"), {}),
    ("TEST-01", dans("tests/test_compte.cpp", u"    void un_compte_neuf_est_vide()", u"    void un_cas_data()\n    {\n    }\n\n    void un_compte_neuf_est_vide()"), {}),
    ("TEST-02", dans("tests/test_compte.cpp", u"        QVERIFY(true);", u"        int x = 1;"), {}),
    ("TEST-03", dans("tests/test_compte.cpp", u"DECLARER_TEST(TestCompte)\n", u""), {}),
    ("TEST-03", dans("tests/test_compte.cpp", u'#include "test_compte.moc"\n', u""), {}),
]
def main():
    echecs = 0
    regles, ctrl = regles_trouvees({})
    if regles:
        echecs += 1
        print("ECHEC : le projet propre produit des constats :")
        for c in ctrl.constats:
            print("   %s:%s %s %s" % (c.chemin, c.ligne, c.regle, c.message))
    else:
        print("OK    : le projet propre ne produit aucun constat")
    for regle, modifs, options in CAS:
        regles, _ = regles_trouvees(modifs, options.get("supprimer", ()))
        if regle in regles:
            print("OK    : %s détectée" % regle)
        else:
            echecs += 1
            print("ECHEC : %s NON détectée (trouvé : %s)" % (regle, ", ".join(sorted(regles)) or "rien"))
    # Le commentaire « qualite:ignore RÈGLE raison » doit faire taire UN constat, avec une raison.
    modifs = dans("src/main.cpp", u"    return 0;", u"    int delai = 4200; // qualite:ignore MAGIE-01 delai du protocole\n    return 0;")
    regles, ctrl = regles_trouvees(modifs)
    if "MAGIE-01" not in regles and ctrl.supprimes == 1:
        print("OK    : qualite:ignore avec raison")
    else:
        echecs += 1
        print("ECHEC : qualite:ignore avec raison")
    modifs = dans("src/main.cpp", u"    return 0;", u"    int delai = 4200; // qualite:ignore MAGIE-01\n    return 0;")
    regles, _ = regles_trouvees(modifs)
    if "MAGIE-01" in regles:
        print("OK    : qualite:ignore SANS raison est refusé")
    else:
        echecs += 1
        print("ECHEC : qualite:ignore sans raison accepté")
    # Sprint 06 : TEST-03 ne vise que les fichiers agreges. Un projet de test autonome
    # (QTEST_MAIN) porte son main() et n'a rien a enregistrer : aucune erreur attendue.
    modifs = dans("tests/test_compte.cpp", u"DECLARER_TEST(TestCompte)",
                  u"QTEST_MAIN(TestCompte)")
    regles, _ = regles_trouvees(modifs)
    if "TEST-03" not in regles:
        print("OK    : TEST-03 épargne un projet de test autonome (QTEST_MAIN)")
    else:
        echecs += 1
        print("ECHEC : TEST-03 signale un projet de test autonome")
    total = len(CAS) + 4
    print("\n%d vérification(s), %d échec(s)." % (total, echecs))
    return 1 if echecs else 0
if __name__ == "__main__":
    sys.exit(main())
