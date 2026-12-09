# Интеграционные тесты FileProcessor (требуют Qt Core, GUI не нужен).
#
# Сборка вне исходников:
#   mkdir -p build && cd build
#   qmake6 ../integration.pro && make -j"$(nproc)"
#   ./processor_test

QT += core
QT -= gui

CONFIG += console c++17 warn_on
CONFIG -= app_bundle

TEMPLATE = app
TARGET = processor_test

INCLUDEPATH += ../..

SOURCES += \
    fp_test.cpp \
    ../../fileprocessor.cpp \
    ../../maskfilter.cpp \
    ../../xorcodec.cpp

HEADERS += \
    ../../fileprocessor.h \
    ../../maskfilter.h \
    ../../xorcodec.h
