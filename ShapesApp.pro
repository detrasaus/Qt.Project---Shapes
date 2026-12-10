# Файл проекта для qmake (его понимает Qt Creator без установки CMake).
QT += core gui widgets sql          # подключаем модули Qt: окна и база данных

greaterThan(QT_MAJOR_VERSION, 4): CONFIG += c++11
TARGET = ShapesApp
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    database.cpp \
    shapedelegate.cpp

HEADERS += \
    mainwindow.h \
    database.h \
    shapedelegate.h
