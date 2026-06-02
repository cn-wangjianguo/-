QT += core gui widgets network multimedia multimediawidgets concurrent

CONFIG += c++11

TARGET = SmartHomeMonitorClient
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/Protocol.cpp \
    src/ApiClient.cpp \
    src/LoginDialog.cpp \
    src/MainWindow.cpp

HEADERS += \
    src/Protocol.h \
    src/ApiClient.h \
    src/LoginDialog.h \
    src/MainWindow.h
