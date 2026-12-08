# Banc d'audit de l'ergonomie des commandes (phase « commandes mortes »).
# Il n'est PAS dans le projet de l'application : il se compile a part, comme le banc de
# captures, pour que la mesure ne pese jamais sur le build du produit.
QT += core gui widgets sql
CONFIG += c++11 console
CONFIG -= app_bundle
TARGET = audit_ergonomie
TEMPLATE = app
DEFINES += QT_DEPRECATED_WARNINGS
INCLUDEPATH += $$PWD/../../..
INCLUDEPATH += $$PWD/../../../src
include($$PWD/../../../src/core/core.pri)
include($$PWD/../../../src/ui/ui.pri)
include($$PWD/../../../src/bonus/bonus.pri)
SOURCES += $$PWD/audit_ergonomie.cpp
