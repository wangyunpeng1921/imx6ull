#include "opencv_ui.h"
#include "ui_opencv_ui.h"
#include <QImage>
#include <QPixmap>
#include <QDir>
#include <QCoreApplication>
#include <QPainter>
#include <QDebug>


opencv_ui::opencv_ui(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::opencv_ui)
{
    ui->setupUi(this);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &opencv_ui::updateFrame);

    // 初始化时加载模型文件
    if(!loadCascadeFile()) {
        QMessageBox::critical(this, "错误",
            "人脸检测模型加载失败，部分功能将不可用");
    }

}

opencv_ui::~opencv_ui()
{
    if(videoCap.isOpened()) {
        videoCap.release();
    }
    delete ui;
}

bool opencv_ui::loadCascadeFile()
{
    // 嵌入式平台上的可能路径
    QStringList possiblePaths = {
        "/mnt/haarcascade_frontalface_default.xml",  // 开发板挂载目录
        "/usr/share/opencv4/haarcascades/haarcascade_frontalface_default.xml",
        QCoreApplication::applicationDirPath() + "/haarcascade_frontalface_default.xml",
        "/home/book/opencv/opencv-4.6.0/data/haarcascades/haarcascade_frontalface_default.xml"
    };

    foreach(const QString &path, possiblePaths) {
        qDebug() << "尝试加载模型文件:" << path;
        if(QFile::exists(path)) {
            if(faceCascade.load(path.toStdString())) {
                qDebug() << "成功加载模型文件:" << path;
                return true;
            }
        }
    }
    return false;
}

void opencv_ui::on_begin_button_clicked()
{
    if(timer->isActive()) return;

    // 嵌入式平台特殊配置：使用V4L2驱动和明确设备路径
    videoCap.open("/dev/video1", cv::CAP_V4L2);

    if(!videoCap.isOpened()) {
        QMessageBox::warning(this, "警告",
            QString("无法打开摄像头 /dev/video1\n错误: %1").arg(strerror(errno)));
        return;
    }

    // 设置摄像头参数（适合嵌入式设备的配置）
    videoCap.set(cv::CAP_PROP_FRAME_WIDTH, 640);  // 降低分辨率减轻负载
    videoCap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
    videoCap.set(cv::CAP_PROP_FPS, 15);          // 降低帧率

    timer->start(66);  // ~15 FPS
}

void opencv_ui::on_End_button_clicked()
{
    timer->stop();
    if(videoCap.isOpened()) {
        videoCap.release();
    }
    ui->videoLabel->clear();
}

void opencv_ui::updateFrame()
{
    if(!videoCap.isOpened()) return;

    cv::Mat frame;    //Mat 是 OpenCV 中最基本的图像容器
    if(!videoCap.read(frame)) {
        qDebug() << "帧读取失败:" << strerror(errno);
        timer->stop();
        videoCap.release();
        return;
    }

    // 嵌入式平台优化：缩小图像以加快处理速度
    cv::resize(frame, frame, cv::Size(320, 240));   //OpenCV 的图像缩放函数，将输入图像调整到指定尺寸。​​第一个 frame​​：输入图像（源图像）,​​第二个 frame​​：输出图像（这里与输入是同一个对象，表示原地修改）

    detectAndDrawFaces(frame);  //

    // 转换为Qt可显示的格式
    cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);   //将OpenCV默认的BGR排列（蓝-绿-红）转换为Qt等图形库常用的RGB排列（红-绿-蓝）,直接修改原图像数据
    // 转换为QImage
    QImage img(frame.data, frame.cols, frame.rows, frame.step, QImage::Format_RGB888);
    QPixmap pix = QPixmap::fromImage(img);

    // 计算缩放比例并居中显示
    double scale = qMin(
        (double)ui->videoLabel->width() / pix.width(),
        (double)ui->videoLabel->height() / pix.height()
    );

    QSize scaledSize = pix.size() * scale;
    QPixmap scaledPix = pix.scaled(scaledSize,
                                  Qt::KeepAspectRatio,
                                  Qt::SmoothTransformation);

    // 创建空白画布并居中绘制
    QPixmap finalPix(ui->videoLabel->size());
    finalPix.fill(Qt::black); // 背景填充黑色

    QPainter painter(&finalPix);
    painter.drawPixmap(
        (ui->videoLabel->width() - scaledSize.width()) / 2,  // 水平居中
        (ui->videoLabel->height() - scaledSize.height()) / 2, // 垂直居中
        scaledPix
    );

    ui->videoLabel->setPixmap(finalPix);
}

void opencv_ui::detectAndDrawFaces(cv::Mat &frame)
{
    if(faceCascade.empty()) return;     //检查人脸检测分类器 faceCascade 是否已加载

    std::vector<cv::Rect> faces;        //faces: 用于存储检测到的人脸矩形区域
    cv::Mat grayFrame;                  //grayFrame: 用于存储转换后的灰度图像

    cv::cvtColor(frame, grayFrame, cv::COLOR_BGR2GRAY);    //将彩色图像转换为灰度图像（人脸检测通常在灰度图像上进行）
    cv::equalizeHist(grayFrame, grayFrame);                //对灰度图像进行直方图均衡化，增强对比度，提高检测率

    // 优化参数以适应嵌入式设备存储检测到的人脸矩形坐标（cv::Rect对象列表）,
    // 每个Rect包含：x（左上角X坐标）、y（左上角Y坐标）、width（宽度）、height（高度）
    //scaleFactor = 1.1（缩放因子）控制图像金字塔的缩放步长（每次图像缩小的比例）
    // ​​minNeighbors = 3（最小邻居数）
    //过滤误检的阈值（基于候选矩形区域的邻近矩形数量）,人脸区域通常会被多个相邻窗口检测到，而误检往往是孤立的
    //flags = cv::CASCADE_SCALE_IMAGE（标志）​,使用更快的检测方法（直接缩放图像而非特征窗口）。
    // ​​minSize = Size(10, 10)（最小人脸尺寸）​,忽略小于此尺寸的检测结果。
    faceCascade.detectMultiScale(grayFrame, faces, 1.1, 3,
                                cv::CASCADE_SCALE_IMAGE, cv::Size(20, 20));


    //遍历检测结果​​：循环处理faces向量中的每个检测到的人脸区域。
    //​​绘制矩形框​​：在原图frame上用绿色线条标出人脸位置。
    for(size_t i = 0; i < faces.size(); i++) {
        cv::rectangle(frame, faces[i], cv::Scalar(0, 255, 0), 2);
    }
}



void opencv_ui::on_returnButton_clicked()
{
    if(timer->isActive()) {
        timer->stop();
        if(videoCap.isOpened()) {
            videoCap.release();
        }
    }
    emit returnToMain();
    this->hide();
}

