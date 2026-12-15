QT += core gui quick quickcontrols2 network testlib
CONFIG += c++17 testcase
TARGET = omamastery_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/struggles.h ../src/studentnotes.h ../src/finishstrong.h ../src/manageclasses.h ../src/documents.h ../src/connect/connect.h ../src/connect/http.h ../src/connect/importer.h ../src/backend.h ../src/classbook.h ../src/samples.h ../src/school.h ../src/theme.h ../src/translator.h
SOURCES += omamastery_tests.cpp ../src/struggles.cpp ../src/studentnotes.cpp ../src/finishstrong.cpp ../src/manageclasses.cpp ../src/documents.cpp ../src/connect/connect.cpp ../src/connect/http.cpp ../src/connect/importer.cpp ../src/backend.cpp ../src/classbook.cpp ../src/samples.cpp ../src/school.cpp \
           ../src/theme.cpp ../src/translator.cpp
