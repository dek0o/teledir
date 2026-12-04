CONFIG += console c++17
CONFIG -= app_bundle qt

TARGET = teledir-console
TEMPLATE = app

INCLUDEPATH += ../src/core
SOURCES += ../src/console/main.cpp \
           ../src/core/contact.cpp \
           ../src/core/validators.cpp \
           ../src/core/filerepository.cpp \
           ../src/core/phonebook.cpp
