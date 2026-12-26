include(../ePages.pro)
QT += testlib
CONFIG += testcase
CONFIG -= app_bundle
TARGET = document_test
VPATH += $$PWD/..
INCLUDEPATH += $$PWD/.. $$PWD/../external/qcustomplot
SOURCES -= main.cpp
SOURCES += document_test.cpp
