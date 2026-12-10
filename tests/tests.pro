# Projet de tests SEPARE de l'application : un probleme de test ne peut jamais empecher
# le professeur de compiler Cashflood.pro. Il se lance a part (ouvrir ce fichier dans Qt Creator).

# Pas de "gui" : les tests ne creent aucune fenetre. testlib fournit QtTest.
QT += core sql testlib
QT -= gui

CONFIG += c++11 console
# ---------------------------------------------------------------------------
# Bruit de compilation des en-tetes de Qt (mesure du 08/12/2026) : avec les GCC recents,
# <QtTest> tire QtCore/qfutureinterface.h, qui declenche
#   « template-id not allowed for constructor in C++20 [-Wtemplate-id-cdtor] »
# une fois par fichier de test. Ce n'est PAS notre code : l'application, qui n'inclut pas
# QtTest, compile avec 0 avertissement.
# Le drapeau n'existe qu'a partir de GCC 11 : sur un compilateur plus ancien, GCC ne le
# connait pas et l'ajoute a la liste des erreurs des qu'une autre erreur survient (constate
# sur le poste en Qt 5.12 : « unrecognized command line option '-Wno-template-id-cdtor' »).
# On ne le pose donc que si la version du compilateur le justifie, et on ne tait que ce
# diagnostic-la : tous les autres avertissements restent actifs.
# ---------------------------------------------------------------------------
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

# "core" tel qu'il est livre : on inclut le MEME core.pri que l'application.
INCLUDEPATH += $$PWD/../src $$PWD
include($$PWD/../src/core/core.pri)

# S10a : les bonus aussi, par le MEME bonus.pri que l'application. Un bonus est du code sans
# fenetre (ici : l'export CSV), donc il se teste dans ce projet, pas dans tests_ui.pro.
include($$PWD/../src/bonus/bonus.pri)

HEADERS += $$PWD/registre_tests.h
SOURCES += $$PWD/main_tests.cpp

# BO-3 (BO3-02) : le modele des categories ne vit PLUS dans ce projet. Il porte desormais une
# pastille (Qt::DecorationRole, CO-9), donc il rend un QPixmap et a besoin de QtGui -- que ce
# projet refuse (QT -= gui). Il a suivi son test dans tests_pastilles.pro.
# C'est la troisieme fois que la meme regle s'applique : un projet sans interface ne compile
# pas un fichier qui touche a QtGui ou QtWidgets.

# Tous les fichiers test_*.cpp sont pris automatiquement : personne n'a de ligne a ajouter.
# Apres avoir cree un NOUVEAU fichier de test : Construire -> Executer qmake.
SOURCES += $$files($$PWD/test_*.cpp)

# SAUF ceux qui ont besoin de QtWidgets. Ce projet-ci compile SANS gui (QT -= gui) : y glisser
# un test de widget fait echouer la compilation sur « QComboBox: No such file or directory »,
# et c'est exactement ce qui est arrive quand test_barre_filtres.cpp est entre dans le depot
# (mesure du 07/12/2026 : tests.pro ne compilait plus, alors qu'il annoncait 423 cas).
# Ces tests-la vivent dans tests_ui.pro, qui demande widgets.
SOURCES -= $$PWD/test_barre_filtres.cpp

# Meme regle pour le dock : test_dock.cpp cree des widgets (QToolButton, QEvent::Enter). Il vit
# dans tests_dock.pro. Le 07/12, l'ajout de ce fichier a fait echouer tests.pro exactement comme
# test_barre_filtres.cpp l'avait fait : un projet QT -= gui ne compile pas d'en-tete de widget.
# C'est la deuxieme fois : la ligne est ici pour que la troisieme n'arrive pas.
SOURCES -= $$PWD/test_dock.cpp

# Meme regle, troisieme occurrence : test_modele_categories.cpp exige QPixmap depuis que le
# modele decore la colonne du nom. Il vit dans tests_pastilles.pro, avec les pastilles.
SOURCES -= $$PWD/test_modele_categories.cpp

# Quatrieme occurrence, BO-1 (S11a) : test_graphiques.cpp cree des widgets (il demande la vue
# des graphiques et la detruit). Meme regle, meme endroit que les trois autres.
SOURCES -= $$PWD/test_graphiques.cpp

# Et test_pastilles.cpp, pour la meme raison : QPixmap, QPainter et le dialogue des
# categories. La regle tient en une phrase : un projet QT -= gui ne compile aucun
# fichier de test qui touche a l'interface, pas seulement ceux qui creent une fenetre.
SOURCES -= $$PWD/test_pastilles.cpp
# S15 : le dialogue de récurrence est un test Widgets, compilé séparément.
SOURCES -= $$PWD/test_s15_ui.cpp

# Cinquieme occurrence, sprint 01 du Lot 1 : test_theme.cpp pose une QApplication, cree des
# widgets (QLabel, QPushButton, QProgressBar) et lit la QPalette de l'application. Il vit dans
# tests_theme.pro, qui demande widgets. Sans cette ligne, tests.pro ne compile plus du tout
# (« QApplication: No such file or directory ») — verifie le 09/12/2026 : c'est bien arrive.
SOURCES -= $$PWD/test_theme.cpp
SOURCES -= $$PWD/test_mise_en_page.cpp

# Sixieme occurrence, sprint 04 du Lot 1 : test_mise_en_page.cpp monte la fenetre complete
# (base, six services, Qt Charts) pour mesurer des hauteurs de pages. Il vit dans
# tests_mise_en_page.pro. La regle n'a pas change depuis le 07/12 : un projet QT -= gui ne
# compile aucun fichier de test qui touche a l'interface.
SOURCES -= $$PWD/test_deselection.cpp

# Sixieme occurrence, sprint 02 du Lot 1 : test_icones.cpp cree une QApplication, un
# QPushButton desactive et lit la ressource des icones. Il vit dans tests_icones.pro.
# Sans cette ligne, tests.pro ne compile plus (« QApplication: No such file or directory »),
# exactement comme avec test_theme.cpp au sprint precedent.
SOURCES -= $$PWD/test_icones.cpp

# Septieme occurrence, correctif C13 du 11/12/2026 : test_dialogue_solde.cpp monte un
# DialogueTransaction, donc Qt Widgets (QComboBox, QLineEdit, QLabel). Il vit dans
# tests_solde.pro. L'oubli de cette ligne ne se voit PAS si l'on se contente de « make » sur
# un Makefile deja genere : qmake est le seul a reevaluer le wildcard. Un « Run qmake » dans
# Qt Creator suffisait a rendre tests.pro non compilable
# (« QComboBox: No such file or directory ») — constate le 11/12/2026.
SOURCES -= $$PWD/test_dialogue_solde.cpp

# Huitieme occurrence, sprint 07 du 12/12/2026 : test_toast.cpp cree une QApplication, une
# PileToasts et des Toast (QFrame, QLabel, QPushButton). Il vit dans tests_toast.pro, qui
# demande widgets. Meme regle que les sept precedentes, meme consequence si on l'oublie :
# avec le wildcard de la ligne 48, tests.pro ne compile plus apres un « Run qmake ».
SOURCES -= $$PWD/test_toast.cpp

# Neuvieme occurrence, sprint 08 du 13/12/2026 : test_etiquettes_ui.cpp cree des widgets
# (DialogueTransaction, DialogueEtiquettes, PageTransactions) et peint un QPixmap de puce.
# Il vit dans tests_etiquettes.pro, qui demande widgets ET sql. Meme regle que les huit
# precedentes, meme consequence si on l'oublie : avec le wildcard plus haut, tests.pro ne
# compile plus apres un « Run qmake » (« QApplication: No such file or directory »).
SOURCES -= $$PWD/test_etiquettes_ui.cpp
# Correctif C14 : test_saisie_montants.cpp cree des dialogues (widgets) ; il a son propre
# projet, et ne doit pas entrer dans celui-ci (dixieme occurrence de la regle).
SOURCES -= $$PWD/test_saisie_montants.cpp
# S09 : ce test monte une QApplication ; il vit dans tests_demo.pro.
SOURCES -= $$PWD/test_demo_ui.cpp
# S10 : test widget exécuté dans tests_calendrier_thermique.pro.
SOURCES -= $$PWD/test_calendrier_thermique.cpp
# S10 : test d'intégration graphique dans son propre exécutable QApplication.
SOURCES -= $$PWD/test_s10_ui.cpp

# S11 : executable Qt Widgets autonome.
SOURCES -= $$PWD/test_palette_commandes.cpp
# S12 : executable autonome.
SOURCES -= $$PWD/test_analyseur_saisie.cpp
SOURCES -= $$PWD/test_s12_ui.cpp

# S19 : executable QApplication autonome.
SOURCES -= $$PWD/test_toast_lecture.cpp
# S14 : le parcours de dialogues importe Widgets et s'exécute dans tests_s14_ui.pro.
SOURCES -= $$PWD/test_s14_ui.cpp
# S19 : integration QApplication, executable autonome.
SOURCES -= $$PWD/test_s19_undo.cpp
# S20 : tests QApplication et fenetre dans un executable separe.
SOURCES -= $$PWD/test_s20_accueil.cpp

# S22 : Qt Widgets dans tests_pastilles.
SOURCES -= $$PWD/test_s22_pie.cpp

# S23 : tests Qt Widgets dans tests_pastilles.
SOURCES -= $$PWD/test_s23_barres.cpp

# Test graphique Widgets rattaché à tests_pastilles.pro.
SOURCES -= $$PWD/test_stabilisation_pie.cpp

# Tests widgets de finalisation dans leur projet dédié.
SOURCES -= $$PWD/test_finalisation_accueil.cpp

# Test graphique Widgets exécuté dans tests_pastilles.pro.
SOURCES -= $$PWD/test_finalisation_barres.cpp

# Test graphique exécuté avec QApplication dans tests_pastilles.pro.
SOURCES -= $$PWD/test_suivi_pie_sql.cpp

# Mesure UX autonome, nécessite QApplication.
SOURCES -= $$PWD/test_mesure_accueil_ux.cpp

# Widget Qt Charts : suite dédiée tests_pastilles.pro.
SOURCES -= $$PWD/test_reprise_graphiques.cpp
# S16 : le test de génération nécessite QtGui/Widgets et un QApplication; projet dédié.
SOURCES -= $$PWD/test_generateur_pdf.cpp
