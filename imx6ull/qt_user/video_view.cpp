#include "video_view.h"
#include "ui_video_view.h"
#include <QTimer>
#include <QDateTime>
#include <QDir>
#include <QMessageBox>
#include <QDebug>
#include <QFileInfo>

Video_view::Video_view(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Video_view),
    isRecording(false)
{
    ui->setupUi(this);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Video_view::updateFrame);
}

Video_view::~Video_view()
{
    stopRecording();
    delete timer;
    delete ui;
}

void Video_view::stopRecording() {
    if (isRecording) {
        isRecording = false;
        timer->stop();
        if (videoWriter.isOpened()) videoWriter.release();
        if (capture.isOpened()) capture.release();
    }
}

void Video_view::on_returnButton_clicked() {
    emit returnToMain();
    this->hide();
}

void Video_view::on_takevideo_Button_clicked() {
    if (isRecording) return;

    // 1. 检查目录权限
    QDir dir("/mnt/qt_source/video_source");
    if (!dir.exists() && !dir.mkpath(".")) {
        QMessageBox::critical(this, "错误", "无法创建视频保存目录！");
        return;
    }

    // 测试写入权限
    QString testPath = "/mnt/qt_source/video_source/test_write.tmp";
    QFile testFile(testPath);
    if (!testFile.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "错误",
            QString("目录不可写！\n路径: %1\n错误: %2")
                .arg(testPath)
                .arg(testFile.errorString()));
        return;
    }
    testFile.close();
    QFile::remove(testPath);

    // 2. 打开摄像头
    capture.open("/dev/video1", cv::CAP_V4L2);
    if (!capture.isOpened()) {
        QMessageBox::critical(this, "错误",
            "无法打开摄像头 /dev/video1！\n请检查：\n1. 设备是否存在\n2. 是否被其他程序占用");
        return;
    }

    // 3. 获取摄像头参数（强制设置分辨率确保兼容性）
    capture.set(cv::CAP_PROP_FRAME_WIDTH, 640);
    capture.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
    int frameWidth = capture.get(cv::CAP_PROP_FRAME_WIDTH);
    int frameHeight = capture.get(cv::CAP_PROP_FRAME_HEIGHT);
    double fps = capture.get(cv::CAP_PROP_FPS);
    if (fps <= 0) fps = 10.0; // 嵌入式设备建议用25fps

    qDebug() << "摄像头参数:"
             << frameWidth << "x" << frameHeight
             << "FPS:" << fps;

    // 4. 创建视频文件（优先尝试MJPG+AVI，兼容性最好）
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString filename = QString("/mnt/qt_source/video_source/video_%1.avi").arg(timestamp);

    int fourcc = cv::VideoWriter::fourcc('M', 'J', 'P', 'G'); // 强制使用MJPG
    videoWriter.open(filename.toStdString(), fourcc, fps, cv::Size(frameWidth, frameHeight));

    if (!videoWriter.isOpened()) {
        QMessageBox::critical(this, "错误",
            QString("无法创建视频文件！\n路径: %1\n编码器: MJPG").arg(filename));
        capture.release();
        return;
    }

    // 5. 开始录制
    isRecording = true;
    timer->start(1000 / fps);

}

void Video_view::on_stop_video_Button_clicked() {
    stopRecording();
    QMessageBox::information(this, "提示", "视频录制已停止并保存");
}

void Video_view::updateFrame() {
    if (!isRecording || !capture.isOpened()) return;

    cv::Mat frame;
    capture >> frame;
    if (frame.empty()) {
        qDebug() << "警告: 捕获到空帧！";
        return;
    }

    // 写入视频文件
    videoWriter.write(frame);

    // 显示预览（BGR转RGB）
    cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);
    QImage qimg(frame.data, frame.cols, frame.rows,
               frame.step, QImage::Format_RGB888);


    // 修改后的显示代码（保持宽高比+居中）
    QPixmap pix = QPixmap::fromImage(qimg);
    pix = pix.scaled(ui->videoLabel->size(),
                    Qt::KeepAspectRatio,  // 保持宽高比
                    Qt::SmoothTransformation); // 平滑缩放

    ui->videoLabel->setPixmap(pix);
    ui->videoLabel->setAlignment(Qt::AlignCenter);  // 关键：设置居中
}
