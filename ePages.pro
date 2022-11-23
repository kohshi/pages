#-------------------------------------------------
#
# Project created by QtCreator 2012-12-15T09:19:41
#
#-------------------------------------------------

QT += core gui xml
QT += printsupport
QT += widgets


TARGET = ePages
TEMPLATE = app


SOURCES += main.cpp\
        ePages.cpp \
    AnalysisDialog.cpp \
    PageLabel.cpp \
    Page.cpp \
    MainGraphicsView.cpp \
    InspectorDialog.cpp \
    external/qcustomplot/qcustomplot.cpp

HEADERS  += ePages.h \
    AnalysisDialog.h \
    PageLabel.h \
    Page.h \
    MainGraphicsView.h \
    InspectorDialog.h \
    external/qcustomplot/qcustomplot.h

FORMS    += ePages.ui \
    AnalysisDialog.ui \
    InspectorDialog.ui

macx: LIBS += -L/opt/homebrew/Cellar/quazip/1.3/lib/ -L/opt/homebrew/Cellar/poppler/22.08.0/lib/ -lquazip1-qt6.1.3 -lpoppler
macx: ICON = ePages.icns

INCLUDEPATH += external/qcustomplot/
INCLUDEPATH += /opt/homebrew/Cellar/quazip/1.3/include
INCLUDEPATH += /opt/homebrew/Cellar/poppler/22.08.0/include
DEPENDPATH += /opt/homebrew/Cellar/quazip/1.3/lib/
DEPTHDPATH += /opt/homebrew/Cellar/poppler/22.08.0/lib
