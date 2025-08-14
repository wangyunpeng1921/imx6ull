#ifndef CAMERA_UI_H
#define CAMERA_UI_H

#include <QWidget>
#include <QTimer>
#include <QPixmap>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <QDebug>
#include <QTime>
#include <QMessageBox>
#include <QDir>
#include <QPainter>

#include <QProcess>
#include <QDateTime>
#include <QtCore/QScopeGuard>

namespace Ui {
class Camera_ui;
}

class Camera_ui : public QWidget
{
    Q_OBJECT

public:
    explicit Camera_ui(QWidget *parent = nullptr);
    ~Camera_ui();

private slots:
    void on_takephoto_Button_clicked();
    void on_returnButton_clicked();
    void updateCameraFrame();

    void on_view_photo_Button_clicked();



private:
    Ui::Camera_ui *ui;
    int camera_fd;
    QTimer *frameTimer;

    unsigned char *frameBuffer;
    unsigned char *rgbBuffer;
    size_t frameSize;
    int width;
    int height;



    bool initCamera(int width, int height, unsigned int pixelFormat);
    void closeCamera();
    bool captureFrame();
    void yuyv_to_rgb(unsigned char *yuyv, unsigned char *rgb, int width, int height);

signals:
    void returnToMain();
    void view_photo_from_Camera();
};

#endif // CAMERA_UI_H
