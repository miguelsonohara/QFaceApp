#-------------------------------------------------
#
# Project created by QtCreator 2024-12-07T20:28:26
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = qface
TEMPLATE = app

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

CONFIG += c++11
INCLUDEPATH += /home/ssavior/rknn_face_qt_app
LIBS += -lrknn_face -lrga -lpthread

QMAKE_CXXFLAGS += -fpermissive


SOURCES += \
        main.cpp \
        page/home/mainwindow.cpp \
        module/drm/videoitem.cpp \
        module/switch/switch.cpp \
        module/keyboard/qtkeyboard.cpp \
        module/dialog/wlanpassworddialog.cpp \
        page/taskBar/taskbar.cpp \
        page/login/loginWidget.cpp \
        page/setting/settingswidget.cpp \
        page/setting/deviceinfo/deviceinfowidget.cpp \
        page/setting/wlan/wlanwidget.cpp \
        page/setting/display/displaywidget.cpp \
        page/setting/sound/soundwidget.cpp \
        page/setting/odooserver/odooserverwidget.cpp \
        page/setting/dboardserver/dboardserverwidget.cpp \
        page/setting/security/securitywidget.cpp \
        page/setting/usermanagement/usermanagementwidget.cpp

HEADERS += \
        page/home/mainwindow.h \
        module/drm/videoitem.h \
        module/switch/switch.h \
        module/dialog/wlanpassworddialog.h \
        module/keyboard/qtkeyboard.h \
        page/taskBar/taskbar.h \
        page/login/loginWidget.h \
        page/setting/settingswidget.h \
        page/setting/deviceinfo/deviceinfowidget.h \
        page/setting/wlan/wlanwidget.h \
        page/setting/display/displaywidget.h \
        page/setting/sound/soundwidget.h \
        page/setting/odooserver/odooserverwidget.h \
        page/setting/dboardserver/dboardserverwidget.h \
        page/setting/security/securitywidget.h \
        page/setting/usermanagement/usermanagementwidget.h


FORMS += \
    module/keyboard/qtkeyboard.ui

RESOURCES += \
    qfaceapp.qrc

DISTFILES += \
    images/01.svg \
    images/04.svg \
    images/01.svg \
    images/04.svg

