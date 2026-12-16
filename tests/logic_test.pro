# The console test program for the logic files (no windows, no Qt code)
TEMPLATE = app
TARGET = logic_test

CONFIG += console c++17
CONFIG -= qt app_bundle

INCLUDEPATH += ..

SOURCES += \
    logic_test.cpp \
    ../accounts.cpp \
    ../appointments.cpp \
    ../database.cpp \
    ../doctors.cpp \
    ../patients.cpp
