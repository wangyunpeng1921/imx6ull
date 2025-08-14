#ifndef MAP_UI_H
#define MAP_UI_H

#include <QWidget>
#include <QTextEdit>
#include <linux/input.h>
#include <fcntl.h>
#include <QTimer>
#include <unistd.h>
#include <QDateTime>
#include <QMap>
#include <QString>
#include <QLabel>
#include <QDebug>
#include <QThread>
#include <termios.h>
#include <stdlib.h>
#include <QLCDNumber>

#include <QMutex>
#include <QMutexLocker>

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSslConfiguration>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDateTime>
#include <QTimeZone>

struct Location_data
{
    char buf[1000];
    char time[100];
    char Lat[100];
    char ns[100];
    char Lng[100];
    char ew[100];
    float fLat, fLng;
    QString location;
};

namespace Ui {
class Map_ui;
}

class Map_ui : public QWidget
{
    Q_OBJECT

public:
    explicit Map_ui(QWidget *parent = nullptr);
    ~Map_ui();

private slots:
    void on_returnButton_clicked();

    void on_Get_locationi_button_clicked();

    void on_End_get_button_clicked();

    void on_Get_real_position_button_clicked();

private:
    Ui::Map_ui *ui;

    QString m_serial_com = "/dev/ttymxc5";
    int m_fd_serial = -1;

    QTimer *m_get_serialTimer;

    void get_location();
    void updata_location();
    void get_real_position();

    QLCDNumber *m_position_x; // 显示x_position
    QLCDNumber *m_position_y; // 显示y_position


    struct Location_data m_location_data;

    struct termios newtio, oldtio;

    mutable QMutex m_serialMutex; // mutable允许在const函数中加锁


signals:
    void returnToMain();
    void locationUpdated();


};

#endif // MAP_UI_H
