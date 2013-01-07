#-------------------------------------------------
#
# Project created by QtCreator 2012-12-15T09:19:41
#
#-------------------------------------------------

QT       += core gui xml

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = ePages
TEMPLATE = app


SOURCES += main.cpp\
        ePages.cpp \
    AnalysisDialog.cpp \
    PageLabel.cpp \
    Page.cpp \
    MainGraphicsView.cpp \
    InspectorDialog.cpp

HEADERS  += ePages.h \
    AnalysisDialog.h \
    PageLabel.h \
    Page.h \
    MainGraphicsView.h \
    InspectorDialog.h

FORMS    += ePages.ui \
    AnalysisDialog.ui \
    InspectorDialog.ui

macx: LIBS += -Lexternal/quazip/MacOS/release/quazip.framework/Contents -Lexternal/qwt/MacOS/release/qwt.framework/Contents -lquazip -lqwt
macx: ICON = ePages.icns

INCLUDEPATH += /Developer/qt/quazip/include
INCLUDEPATH += /usr/local/qwt-6.0.2/include
DEPENDPATH += external/quazip/MacOS/release/quazip.framework/Contents
DEPTHDPATH += external/qwt/MacOS/release/qwt.framwork/Contents
