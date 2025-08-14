#ifndef OPENCV_UI_H
#define OPENCV_UI_H

#include <QWidget>
#include <QTimer>
#include <QMessageBox>
#include <QFile>
#include <QDebug>
#include <opencv2/opencv.hpp>
#include <opencv2/objdetect.hpp>

#include <opencv2/ml.hpp>  // 使用OpenCV机器学习模块

namespace Ui {
class opencv_ui;
}

class opencv_ui : public QWidget
{
    Q_OBJECT

public:
    explicit opencv_ui(QWidget *parent = nullptr);
    ~opencv_ui();

private slots:
    void on_returnButton_clicked();
    void on_begin_button_clicked();
    void on_End_button_clicked();
    void updateFrame();

private:
    Ui::opencv_ui *ui;
    QTimer *timer;
    cv::VideoCapture videoCap;
    cv::CascadeClassifier faceCascade;

    bool loadCascadeFile();
    void detectAndDrawFaces(cv::Mat &frame);



signals:
    void returnToMain();
};

#endif // OPENCV_UI_H
