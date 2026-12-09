# Projet de tests des NOTIFICATIONS EPHEMERES (sprint 07, N-6), separe de tests.pro.
#
# Pourquoi un dixieme projet : test_toast.cpp porte son propre QTEST_MAIN, et un projet ne
# peut pas avoir deux main(). Il faut aussi le socle visuel (theme, jetons, icones) sans la
# fenetre principale ni Qt Charts : ces tests mesurent un widget, pas une application.
#
# Usage : qmake tests_toast.pro && make -j6 && QT_QPA_PLATFORM=offscreen ./tests_toast

QT += core widgets sql testlib
QT -= gui

CONFIG += c++11 console
# Meme bruit d'en-tete QtTest que les autres projets : le drapeau n'est pose que si le
# compilateur le connait (voir tests_dock.pro pour le detail de la mesure).
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_toast_lecture
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME socle que l'application : palette, theme, jetons, icones, et le widget teste.
HEADERS += $$PWD/../src/ui/palette.h $$PWD/../src/ui/widgets/toast.h
SOURCES += $$PWD/../src/ui/palette.cpp $$PWD/../src/ui/widgets/toast.cpp
HEADERS += $$PWD/../src/ui/theme.h $$PWD/../src/ui/jetons.h
SOURCES += $$PWD/../src/ui/theme.cpp
include($$PWD/../src/ui/icones_svg.pri)
HEADERS += $$PWD/../src/ui/icones.h
SOURCES += $$PWD/../src/ui/icones.cpp

SOURCES += $$PWD/test_toast_lecture.cpp
