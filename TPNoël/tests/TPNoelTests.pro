# Tests automatiques des regles du jeu (Qt Test)
QT       += core gui testlib
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG   += c++11 console testcase
CONFIG   -= app_bundle
TARGET    = TPNoelTests
TEMPLATE  = app

INCLUDEPATH += ..

SOURCES += \
    tst_regles.cpp \
    ../utilitaire.cpp \
    ../moteurdejeu.cpp \
    ../niveau.cpp \
    ../joueur.cpp \
    ../cadeau.cpp \
    ../lutin.cpp \
    ../yeti.cpp

HEADERS += \
    ../moteurdejeu.h
