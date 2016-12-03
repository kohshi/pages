#-------------------------------------------------
#
# Project created by QtCreator 2012-12-15T09:19:41
#
#-------------------------------------------------

QT       += core gui xml
QT += printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets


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

macx: LIBS += -L/usr/local/Cellar/quazip/0.7.2_1/lib/ -L/usr/local/Cellar/poppler/0.49.0/lib/ -lquazip -lpoppler-qt5
macx: ICON = ePages.icns

INCLUDEPATH += external/qcustomplot/
INCLUDEPATH += /usr/local/Cellar/quazip/0.7.2_1/include
INCLUDEPATH += /usr/local/Cellar/poppler/0.49.0/include
DEPENDPATH += /usr/local/Cellar/quazip/0.7.2_1/lib/
DEPTHDPATH += /usr/local/Cellar/poppler/0.49.0/lib
