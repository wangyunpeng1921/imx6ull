#include "camera_ui.h"
#include "ui_camera_ui.h"


Camera_ui::Camera_ui(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Camera_ui),
    camera_fd(-1),
    frameTimer(nullptr),
    frameBuffer(nullptr),
    rgbBuffer(nullptr),
    frameSize(0),
    width(640),
    height(480)
{
    ui->setupUi(this);

    // 根据图片信息，，YUYV格式
    if (initCamera(width, height, V4L2_PIX_FMT_YUYV)) {
        frameTimer = new QTimer(this);
        connect(frameTimer, &QTimer::timeout, this, &Camera_ui::updateCameraFrame);
        frameTimer->start(33); // 约30fps
    }
}

Camera_ui::~Camera_ui()
{
    closeCamera();
    delete ui;
}

bool Camera_ui::initCamera(int width, int height, unsigned int pixelFormat)
{
    // 打开摄像头设备
    camera_fd = open("/dev/video1", O_RDWR | O_NONBLOCK);
    if (camera_fd < 0) {
        qDebug() << "Failed to open camera";
        return false;
    }

    // 查询摄像头能力
    struct v4l2_capability cap;
    if (ioctl(camera_fd, VIDIOC_QUERYCAP, &cap) < 0) {
        qDebug() << "Failed to query capabilities";
        closeCamera();
        return false;
    }

    // 检查是否支持视频捕获
    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        qDebug() << "Device does not support video capture";
        closeCamera();
        return false;
    }

    // 设置视频格式 - 使用图片中显示的成功设置: 1280x720 YUYV
    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = width;
    fmt.fmt.pix.height = height;
    fmt.fmt.pix.pixelformat = pixelFormat;
    fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;

    if (ioctl(camera_fd, VIDIOC_S_FMT, &fmt) < 0) {
        qDebug() << "Failed to set format";
        closeCamera();
        return false;
    }

    // 验证实际设置的格式
    if (fmt.fmt.pix.pixelformat != pixelFormat) {
        qDebug() << "Camera doesn't support requested format, using" << fmt.fmt.pix.pixelformat;
    }

    qDebug() << "Set format ok:" << fmt.fmt.pix.width << "x" << fmt.fmt.pix.height;

    // 申请缓冲区
    struct v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req));
    req.count = 4; // 使用多个缓冲区提高性能
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(camera_fd, VIDIOC_REQBUFS, &req) < 0) {
        qDebug() << "Failed to request buffers";
        closeCamera();
        return false;
    }

    // 映射缓冲区
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.index = 0;

    if (ioctl(camera_fd, VIDIOC_QUERYBUF, &buf) < 0) {
        qDebug() << "Failed to query buffer";
        closeCamera();
        return false;
    }

    frameSize = buf.length;
    frameBuffer = (unsigned char*)mmap(NULL, buf.length,
                                      PROT_READ | PROT_WRITE,
                                      MAP_SHARED,
                                      camera_fd,
                                      buf.m.offset);

    if (frameBuffer == MAP_FAILED) {
        qDebug() << "Failed to mmap buffer";
        closeCamera();
        return false;
    }

    // 分配RGB缓冲区用于转换
    rgbBuffer = new unsigned char[width * height * 3];

    // 入队缓冲区
    if (ioctl(camera_fd, VIDIOC_QBUF, &buf) < 0) {
        qDebug() << "Failed to enqueue buffer";
        closeCamera();
        return false;
    }

    // 开始捕获
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(camera_fd, VIDIOC_STREAMON, &type) < 0) {
        qDebug() << "Failed to start streaming";
        closeCamera();
        return false;
    }

    return true;
}

void Camera_ui::closeCamera()
{
    if (frameTimer) {
        frameTimer->stop();
        delete frameTimer;
        frameTimer = nullptr;
    }

    if (frameBuffer) {
        munmap(frameBuffer, frameSize);
        frameBuffer = nullptr;
    }

    if (rgbBuffer) {
        delete[] rgbBuffer;
        rgbBuffer = nullptr;
    }

    if (camera_fd >= 0) {
        enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        ioctl(camera_fd, VIDIOC_STREAMOFF, &type);
        ::close(camera_fd);
        camera_fd = -1;
    }
}

void Camera_ui::updateCameraFrame()
{
    fd_set fds;
    struct timeval tv;
    int r;

    FD_ZERO(&fds);
    FD_SET(camera_fd, &fds);

    // 设置超时
    tv.tv_sec = 2;
    tv.tv_usec = 0;

    r = select(camera_fd + 1, &fds, NULL, NULL, &tv);

    if (r == -1) {
        qDebug() << "select error";
        return;
    } else if (r == 0) {
        qDebug() << "select timeout";
        return;
    }

    // 从缓冲区获取帧
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    if (ioctl(camera_fd, VIDIOC_DQBUF, &buf) < 0) {
        qDebug() << "Failed to dequeue buffer";
        return;
    }

    // 转换YUYV到RGB
    QTime time;
    time.start();
    yuyv_to_rgb(frameBuffer, rgbBuffer, width, height);
    qDebug() << "Conversion took" << time.elapsed() << "ms";

    // 创建QImage
    QImage image(rgbBuffer, width, height, QImage::Format_RGB888);

    // 计算最佳显示尺寸（保持宽高比）
    QSize labelSize = ui->photoLabel->size();
    QPixmap pix = QPixmap::fromImage(image).scaled(
        labelSize,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation);

    // 创建与label同大小的透明画布
    QPixmap finalPixmap(labelSize);
    finalPixmap.fill(Qt::transparent);

    // 在画布上居中绘制图像
    QPainter painter(&finalPixmap);
    int x = (labelSize.width() - pix.width()) / 2;
    int y = (labelSize.height() - pix.height()) / 2;
    painter.drawPixmap(x, y, pix);

    // 设置到label
    ui->photoLabel->setPixmap(finalPixmap);

    // 确保图片居中显示（双重保障）
    ui->photoLabel->setAlignment(Qt::AlignCenter);

    // 重新入队缓冲区
    if (ioctl(camera_fd, VIDIOC_QBUF, &buf) < 0) {
        qDebug() << "Failed to requeue buffer";
    }
}

void Camera_ui::yuyv_to_rgb(unsigned char *yuyv, unsigned char *rgb, int width, int height)
{
    int y, u, v;
    int r, g, b;
    int i, j;

    for (i = 0, j = 0; i < width * height * 3; i += 6, j += 4) {
        // 第一个像素 (Y0 U Y1 V)
        y = yuyv[j];
        u = yuyv[j + 1];
        v = yuyv[j + 3];

        // YUV转RGB公式
        r = y + 1.402 * (v - 128);
        g = y - 0.344 * (u - 128) - 0.714 * (v - 128);
        b = y + 1.772 * (u - 128);

        rgb[i] = qBound(0, r, 255);
        rgb[i + 1] = qBound(0, g, 255);
        rgb[i + 2] = qBound(0, b, 255);

        // 第二个像素
        y = yuyv[j + 2];

        r = y + 1.402 * (v - 128);
        g = y - 0.344 * (u - 128) - 0.714 * (v - 128);
        b = y + 1.772 * (u - 128);

        rgb[i + 3] = qBound(0, r, 255);
        rgb[i + 4] = qBound(0, g, 255);
        rgb[i + 5] = qBound(0, b, 255);
    }
}

void Camera_ui::on_takephoto_Button_clicked()
{
    // 拍照功能实现
    if (camera_fd >= 0 && frameBuffer && rgbBuffer) {
        // 转换当前帧
        yuyv_to_rgb(frameBuffer, rgbBuffer, width, height);

        // 确保目录存在
        QDir dir("/mnt/screen_Shot_photo");
        if (!dir.exists()) {
            dir.mkpath(".");
        }

        // 保存为JPEG
        QImage image(rgbBuffer, width, height, QImage::Format_RGB888);
        QString filename = "/mnt/screen_Shot_photo/capture_" +
                          QDateTime::currentDateTime().toString("yyyy_MM_dd_hh_mm_ss") +
                          ".jpg";

        if (image.save(filename, "JPEG", 100)) {  // 90表示JPEG质量(0-100)
            qDebug() << "Photo saved as" << filename;

            // 添加拍照成功弹窗
            QMessageBox::information(this,
                                   tr("拍照成功"),
                                   tr("照片已保存至:\n%1").arg(filename),
                                   QMessageBox::Ok);
        } else {
            qDebug() << "Failed to save photo";

            // 添加拍照失败弹窗
            QMessageBox::warning(this,
                               tr("拍照失败"),
                               tr("无法保存照片至:\n%1").arg(filename),
                               QMessageBox::Ok);
        }
    } else {
        // 摄像头未就绪提示
        QMessageBox::critical(this,
                            tr("摄像头错误"),
                            tr("摄像头未准备好，无法拍照"),
                            QMessageBox::Ok);
    }
}

void Camera_ui::on_returnButton_clicked()
{
    emit returnToMain();
    this->hide();
}

void Camera_ui::on_view_photo_Button_clicked()
{
    emit view_photo_from_Camera();
}
