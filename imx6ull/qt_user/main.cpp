#include "mainwindow.h"
#include <QApplication>
#include <QApplication>

int main(int argc, char *argv[])
{

    // 设置环境变量
    qputenv("QT_QPA_GENERIC_PLUGINS", "tslib:/dev/input/event1");
    qputenv("QT_QPA_PLATFORM", "linuxfb:fb=/dev/fb0");
    qputenv("QT_QPA_FONTDIR", "/usr/lib/fonts/");


    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    return a.exec();
}
