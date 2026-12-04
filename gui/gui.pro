QT += core gui widgets sql
CONFIG += c++17
CONFIG -= app_bundle

TARGET = teledir
TEMPLATE = app

INCLUDEPATH += ../src/core ../src/gui ../src/storage
SOURCES += ../src/gui/main.cpp \
           ../src/gui/mainwindow.cpp \
           ../src/gui/contacttablemodel.cpp \
           ../src/gui/contactdialog.cpp \
           ../src/core/contact.cpp \
           ../src/core/validators.cpp \
           ../src/core/filerepository.cpp \
           ../src/core/phonebook.cpp \
           ../src/storage/postgresrepository.cpp
HEADERS += ../src/gui/mainwindow.h \
           ../src/gui/contacttablemodel.h \
           ../src/gui/contactdialog.h
