#ifndef VIDEO_VIEW_H
#define VIDEO_VIEW_H

#include <QWidget>
#include <opencv2/opencv.hpp>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
namespace Ui {
class Video_view;
}

class Video_view : public QWidget
{
    Q_OBJECT

public:
    explicit Video_view(QWidget *parent = nullptr);
    ~Video_view();

private slots:
    void on_returnButton_clicked();
    void on_takevideo_Button_clicked();
    void on_stop_video_Button_clicked();

signals:
    void returnToMain();  // 添加返回信号

private:
    Ui::Video_view *ui;
    cv::VideoCapture capture;
    cv::VideoWriter videoWriter;
    bool isRecording;
    QTimer *timer;
    void updateFrame();
    void stopRecording();
};

#endif // VIDEO_VIEW_H
