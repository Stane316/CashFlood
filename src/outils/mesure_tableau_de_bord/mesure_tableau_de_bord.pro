# Harnais de mesure du tableau de bord (BO-8, S9b) : temps de rafraichissement sur 5 000
# transactions. Il se compile a part, comme captures_ecrans : la mesure ne pese jamais sur le
# build du produit.
QT += core gui widgets sql
CONFIG += c++11 console
CONFIG -= app_bundle
TARGET = mesure_tableau_de_bord
TEMPLATE = app
DEFINES += QT_DEPRECATED_WARNINGS
INCLUDEPATH += $$PWD/../../..
INCLUDEPATH += $$PWD/../../../src
include($$PWD/../../../src/core/core.pri)
include($$PWD/../../../src/ui/ui.pri)
include($$PWD/../../../src/bonus/bonus.pri)
SOURCES += $$PWD/mesure_tableau_de_bord.cpp
