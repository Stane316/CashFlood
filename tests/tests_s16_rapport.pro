# Tests d'intégration S16 : service de rapport et génération PDF / repli HTML.
QT += core gui widgets sql testlib
!contains(CONFIG, no_printsupport):qtHaveModule(printsupport) {
    QT += printsupport
    DEFINES += CASHFLOOD_AVEC_PRINTSUPPORT
}
CONFIG += c++11 console
CONFIG -= app_bundle
TEMPLATE = app
TARGET = tests_s16_rapport
INCLUDEPATH += $$PWD/../src $$PWD
include($$PWD/../src/core/core.pri)
SOURCES += $$PWD/main_tests_s16_rapport.cpp
SOURCES += $$PWD/test_service_rapport.cpp
SOURCES += $$PWD/test_generateur_pdf.cpp
HEADERS += $$PWD/../src/ui/dialogues/generateur_pdf.h
SOURCES += $$PWD/../src/ui/dialogues/generateur_pdf.cpp
