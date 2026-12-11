# Banc de mesure et de captures du chantier assemblage de l’application (design I).
# Il n'est PAS dans le projet de l'application : il se compile a part, dans son propre
# dossier, pour que la mesure ne pese jamais sur le build du produit (0/0).
QT += core gui widgets sql
CONFIG += c++11 console
CONFIG -= app_bundle
TARGET = captures_ecrans
TEMPLATE = app
DEFINES += QT_DEPRECATED_WARNINGS
INCLUDEPATH += $$PWD/../../..
INCLUDEPATH += $$PWD/../../../src
include($$PWD/../../../src/core/core.pri)
include($$PWD/../../../src/ui/ui.pri)
include($$PWD/../../../src/bonus/bonus.pri)
SOURCES += $$PWD/captures_ecrans.cpp
