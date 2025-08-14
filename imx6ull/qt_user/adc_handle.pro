#-------------------------------------------------
#
# Project created by QtCreator 2025-06-21T04:20:18
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = adc_handle
TEMPLATE = app

QT += network
QT += widgets  # 必须要有这一行
QT += core gui multimedia multimediawidgets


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

SOURCES += \
        main.cpp \
        mainwindow.cpp \
    adc_handle.cpp \
    weather_ui.cpp \
    key_input.cpp \
    map_ui.cpp \
    keylistener.cpp \
    photo_view.cpp \
    camera_ui.cpp \
    opencv_ui.cpp \
    video_player.cpp \
    video_view.cpp

HEADERS += \
        mainwindow.h \
    adc_handle.h \
    weather_ui.h \
    key_input.h \
    map_ui.h \
    keylistener.h \
    photo_view.h \
    camera_ui.h \
    opencv_ui.h \
    video_player.h \
    video_view.h

FORMS += \
        mainwindow.ui \
    adc_handle.ui \
    weather_ui.ui \
    key_input.ui \
    map_ui.ui \
    photo_view.ui \
    camera_ui.ui \
    opencv_ui.ui \
    video_player.ui \
    video_view.ui \
    video_view.ui

# OpenCV配置
INCLUDEPATH += /home/book/opencv/opencv-4.6.0/install/include/opencv4 \
               /home/book/opencv/opencv-4.6.0/install/include

LIBS += -L/home/book/opencv/opencv-4.6.0/install/lib \
        -lopencv_core \
        -lopencv_highgui \
        -lopencv_imgproc \
        -lopencv_videoio \
        -lopencv_imgcodecs \
        -lopencv_objdetect \
        -lopencv_calib3d \  # 新增关键库
        -lopencv_dnn \
        -Wl,-rpath-link=/home/book/opencv/opencv-4.6.0/install/lib  # 解决运行时链接问题
CONFIG += console debug
QT += core
# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
