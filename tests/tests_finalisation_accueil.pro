QT += core gui widgets sql testlib
CONFIG += c++11 console
CONFIG -= app_bundle
TARGET = tests_finalisation_accueil
TEMPLATE = app
INCLUDEPATH += $$PWD/../src $$PWD
include($$PWD/../src/core/core.pri)
include($$PWD/../src/ui/ui.pri)
include($$PWD/../src/bonus/bonus.pri)
SOURCES += $$PWD/test_finalisation_accueil.cpp

# Même ressource d’identité que l’application.
RESOURCES += $$PWD/../resources/cashflood.qrc
