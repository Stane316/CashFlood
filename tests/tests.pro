# Suite métier agrégée, sans QtGui ni QtWidgets : les tests d’interface ont des projets dédiés.
QT += core sql testlib
QT -= gui
CONFIG += c++11 console
# Ce drapeau masque uniquement un diagnostic interne à QtTest avec GCC récent; les autres avertissements restent actifs.
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle
TARGET = tests
TEMPLATE = app
DEFINES += QT_DEPRECATED_WARNINGS
INCLUDEPATH += $$PWD/../src $$PWD
# L’application et cette suite compilent les mêmes sources métier et d’accès aux données.
include($$PWD/../src/core/core.pri)
# Inclut les fonctionnalités additionnelles qui ne nécessitent pas de widgets.
include($$PWD/../src/bonus/bonus.pri)
HEADERS += $$PWD/registre_tests.h
SOURCES += $$PWD/main_tests.cpp
# Le glob prend les tests métier; relancer QMake après l’ajout ou le déplacement d’un fichier.
SOURCES += $$files($$PWD/test_*.cpp)
# Test Widgets : cible dédiée tests_ui.pro.
SOURCES -= $$PWD/test_barre_filtres.cpp
# Test du dock : cible dédiée tests_dock.pro.
SOURCES -= $$PWD/test_dock.cpp
# Le modèle utilise QPixmap : cible dédiée tests_pastilles.pro.
SOURCES -= $$PWD/test_modele_categories.cpp
# Le test de graphique crée des widgets : cible dédiée tests_pastilles.pro.
SOURCES -= $$PWD/test_graphiques.cpp
# Le test de rendu des pastilles crée des widgets : cible dédiée tests_pastilles.pro.
SOURCES -= $$PWD/test_pastilles.cpp
# Le dialogue des récurrences est testé avec Qt Widgets dans une cible séparée.
SOURCES -= $$PWD/test_s15_ui.cpp
# Le test du thème instancie QApplication : cible dédiée tests_theme.pro.
SOURCES -= $$PWD/test_theme.cpp
# La fenêtre complète est testée dans tests_mise_en_page.pro.
SOURCES -= $$PWD/test_mise_en_page.cpp
# Le test de sélection de widgets est isolé dans tests_deselection.pro.
SOURCES -= $$PWD/test_deselection.cpp
# Les ressources et widgets d’icônes sont testés dans tests_icones.pro.
SOURCES -= $$PWD/test_icones.cpp
# Le dialogue de solde dépend de Qt Widgets : cible tests_solde.pro.
SOURCES -= $$PWD/test_dialogue_solde.cpp
# Les notifications Qt Widgets sont testées dans tests_toast.pro.
SOURCES -= $$PWD/test_toast.cpp
# Le parcours des étiquettes utilise plusieurs widgets : cible tests_etiquettes.pro.
SOURCES -= $$PWD/test_etiquettes_ui.cpp
# Les dialogues de saisie sont testés dans leur projet UI dédié.
SOURCES -= $$PWD/test_saisie_montants.cpp
# Le scénario d’accueil de démonstration instancie QApplication.
SOURCES -= $$PWD/test_demo_ui.cpp
# Le calendrier thermique est testé avec Qt Widgets dans son propre projet.
SOURCES -= $$PWD/test_calendrier_thermique.cpp
# Le test d’intégration d’analyse possède son exécutable Qt Widgets.
SOURCES -= $$PWD/test_s10_ui.cpp
# La palette de commandes est testée dans tests_palette.pro.
SOURCES -= $$PWD/test_palette_commandes.cpp
# L’analyseur de saisie dispose de tests_analyseur.pro.
SOURCES -= $$PWD/test_analyseur_saisie.cpp
# La saisie rapide utilise Qt Widgets et une cible dédiée.
SOURCES -= $$PWD/test_s12_ui.cpp
# La lecture des notifications est testée dans tests_toast_lecture.pro.
SOURCES -= $$PWD/test_toast_lecture.cpp
# Import et restauration UI sont testés dans tests_s14_ui.pro.
SOURCES -= $$PWD/test_s14_ui.cpp
# L’intégration annuler/rétablir utilise un exécutable QApplication séparé.
SOURCES -= $$PWD/test_s19_undo.cpp
# Les tests complets de la fenêtre d’accueil sont dans tests_s20_accueil.pro.
SOURCES -= $$PWD/test_s20_accueil.cpp
# Les tests de graphique Qt Widgets sont dans tests_pastilles.pro.
SOURCES -= $$PWD/test_s22_pie.cpp
# Les tests des graphiques en barres sont dans tests_pastilles.pro.
SOURCES -= $$PWD/test_s23_barres.cpp
# Le rendu du graphique circulaire est vérifié dans tests_pastilles.pro.
SOURCES -= $$PWD/test_stabilisation_pie.cpp
# Les tests UI de finalisation sont regroupés dans leur projet dédié.
SOURCES -= $$PWD/test_finalisation_accueil.cpp
# Le graphique en barres est testé dans tests_pastilles.pro.
SOURCES -= $$PWD/test_finalisation_barres.cpp
# Le suivi du graphique circulaire nécessite QApplication.
SOURCES -= $$PWD/test_suivi_pie_sql.cpp
# La mesure UX utilise QApplication et son propre projet.
SOURCES -= $$PWD/test_mesure_accueil_ux.cpp
# La reprise des graphiques est testée dans tests_pastilles.pro.
SOURCES -= $$PWD/test_reprise_graphiques.cpp
# La génération PDF/HTML est testée dans tests_s16_rapport.pro.
SOURCES -= $$PWD/test_generateur_pdf.cpp
