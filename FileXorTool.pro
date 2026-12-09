QT += core gui widgets

CONFIG += c++17 warn_on
TEMPLATE = app
TARGET = FileXorTool

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    fileprocessor.cpp \
    maskfilter.cpp \
    xorcodec.cpp

HEADERS += \
    mainwindow.h \
    fileprocessor.h \
    maskfilter.h \
    xorcodec.h

FORMS += \
    mainwindow.ui

# Правила установки по умолчанию (make install).
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
