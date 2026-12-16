#-------------------------------------------------
#
# TP5 - La hotte du Pere Noel (Qt 5)
#
#-------------------------------------------------

QT       += core gui multimedia

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# le rendu calcule chaque pixel : on optimise aussi en mode Debug
QMAKE_CXXFLAGS_DEBUG += -O2

TARGET = TPNoel
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    utilitaire.cpp \
    moteurdejeu.cpp \
    niveau.cpp \
    joueur.cpp \
    cadeau.cpp \
    lutin.cpp \
    yeti.cpp \
    rendu.cpp \
    son.cpp

HEADERS += \
    mainwindow.h \
    defines.h \
    utilitaire.h \
    moteurdejeu.h \
    niveau.h \
    joueur.h \
    cadeau.h \
    lutin.h \
    yeti.h \
    rendu.h \
    son.h \
    sprites.h

FORMS += \
    mainwindow.ui

RESOURCES += \
    ressources.qrc

DISTFILES += \
    stylesheet.qss \
    fonts/OFL.txt
