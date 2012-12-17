#-------------------------------------------------
#
# Project created by QtCreator 2012-12-15T09:19:41
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = ePages
TEMPLATE = app


SOURCES += main.cpp\
        ePages.cpp \
    ListLabel.cpp

HEADERS  += ePages.h \
    ListLabel.h

FORMS    += ePages.ui

macx: LIBS += -L/Developer/qt/quazip/Release/ -lquazip

INCLUDEPATH += /Developer/qt/quazip
DEPENDPATH += /Developer/qt/quazip
