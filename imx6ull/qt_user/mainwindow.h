#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/input.h>
#include <linux/fb.h>
#include <sys/mman.h>
#include <time.h>
#include <string.h>

#include <QMainWindow>
#include <QDebug>
#include <QDateTime>

#include <keylistener.h>
#include "adc_handle.h"
#include "weather_ui.h"
#include "key_input.h"
#include "map_ui.h"
#include "photo_view.h"
#include "camera_ui.h"
#include "opencv_ui.h"
#include "video_player.h"
#include "video_view.h"

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    QDateTime  CurrentDatetime;  //  = QDateTime::currentDateTime();

    adc_handle   *m_adc_handle;
    Weather_ui   *m_weather;
    Key_input    *m_key_input;
    Map_ui       *m_map_get_ui;
    Photo_view   *m_photo_view_ui;
    Camera_ui    *m_camera_ui = nullptr;
    opencv_ui    *m_opencv_ui = nullptr;
    Video_Player *m_video_player_ui = nullptr;
    Video_view *m_video_view_ui = nullptr;


private slots:
    void on_switch_adc_handle_clicked();
    void handleReturnFrom_adc_handle();       // 处理从adc_handle返回

    void on_Weather_clicked();
    void handleReturnFrom_weather();          // 处理从weather返回

    void on_key_input_button_clicked();       //处理从key_input_ui返回
    void handleReturnFrom_key_input();


    void on_Get_location_Button_clicked();
    void handleReturnFrom_location_get();      //处理从photo_view_ui返回

    void screen_shot_init();                     //屏幕截图

    void on_Get_Screen_shot_Button_clicked();

    void handleReturnFrom_photo_view();      //处理从map_ui返回

    void on_Get_camera_Button_clicked();       //处理从camera_ui返回

    void handleReturnFrom_camera_ui();

    void handleReturnFrom_camera_ui_to_view_photo();

    void on_Go_to_opencv_Button_clicked();
    void handleReturnFrom_opencv_ui();

    void on_Video_player_Button_clicked();
    void handleReturnFrom_video_player_ui();

    void on_Video_view_Button_clicked();

    void handleReturnFrom_video_view_ui();

private:
    Ui::MainWindow *ui;

signals:
    void show_adc_handle_ui();       // 显示副界面的信号
    void show_weather_ui();        // 显示副界面的信号
    void show_key_input_ui();       // 显示副界面的信号
    void show_map_ui();           // 显示副界面的信号
    void show_photo_view_ui();
    void show_opencv_ui();

};

#endif // MAINWINDOW_H
