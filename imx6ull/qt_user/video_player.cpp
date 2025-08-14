#include "video_player.h"
#include "ui_video_player.h"

Video_Player::Video_Player(QWidget *parent) :
    QWidget(parent),

    ui(new Ui::Video_Player)
{
    ui->setupUi(this);
    // 初始化播放器
    setupPlayer();
    // 初始化时间显示
    ui->Filter->setText("00:00:00 / 00:00:00");
    // 加载视频文件
    loadVideoFiles();
}

void Video_Player::loadVideoFiles()
{
    QDir videoDir("/mnt/qt_source/video_source/");
    if (!videoDir.exists()) {
        qWarning() << "Video directory not found:" << videoDir.path();
        return;
    }


    // 获取所有.mp4和.avi文件
    QStringList filters;
    filters << "*.mp4" << "*.avi";
    videoDir.setNameFilters(filters);

    QFileInfoList fileList = videoDir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);

    // 清空现有项并添加默认提示
    ui->comboBox->clear();
    ui->comboBox->addItem("请选择视频文件");

    // 添加视频文件到comboBox
    foreach (const QFileInfo &fileInfo, fileList) {
        ui->comboBox->addItem(fileInfo.fileName(), fileInfo.absoluteFilePath());
    }

    // 如果有视频文件，默认选择第一个
    if (ui->comboBox->count() > 1) {
        ui->comboBox->setCurrentIndex(1);
    }
}

void Video_Player::setupPlayer()
{
    // 在创建播放器前设置环境变量（如果平台支持）
    qputenv("QT_OPENGL", "angle"); // 或者尝试 "desktop", "software"

    // 创建播放器和视频部件
    player = new QMediaPlayer(this);
    videoWidget = new QVideoWidget(this);

    // 设置OpenGL格式（通过QOpenGLWidget）
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGLES);
    format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);

    // 正确设置格式的方式
    if (QOpenGLContext::openGLModuleType() == QOpenGLContext::LibGL) {
        QOpenGLWidget *glWidget = new QOpenGLWidget();
        glWidget->setFormat(format);
        //videoWidget->setAttribute(Qt::WA_AcceptTouchEvents, false);
        //videoWidget->setAttribute(Qt::WA_OpaquePaintEvent);
        videoWidget->setAttribute(Qt::WA_OpaquePaintEvent);
        videoWidget->setAttribute(Qt::WA_NoSystemBackground);

    }

    videoWidget->setMinimumSize(ui->player_label->size());

    // 将视频输出嵌入到黑色Label中
    QVBoxLayout *layout = new QVBoxLayout(ui->player_label);
    layout->addWidget(videoWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    ui->player_label->setLayout(layout);

    player->setVideoOutput(videoWidget);

    // 连接信号槽
    connect(player, &QMediaPlayer::positionChanged, this, &Video_Player::updatePosition);
    connect(player, &QMediaPlayer::durationChanged, this, &Video_Player::updateDuration);
    connect(ui->horizontalSlider, &QSlider::sliderMoved, this, &Video_Player::setPosition);
}

Video_Player::~Video_Player()
{
    delete ui;
}

void Video_Player::on_returnButton_clicked()
{
    emit returnToMain();
    this->hide();
}

void Video_Player::on_player_Button_clicked()
{
    // 如果当前没有选择有效的视频文件
    if (ui->comboBox->currentIndex() <= 0) {
        qWarning() << "No video file selected";
        return;
    }

    // 获取当前选择的视频文件路径
    QString filePath = ui->comboBox->currentData().toString();
    player->setMedia(QUrl::fromLocalFile(filePath));
    player->play();
}

void Video_Player::on_pause_Button_clicked()
{
    player->pause();
}

void Video_Player::on_stop_Button_clicked()
{
    player->stop();
}

void Video_Player::on_comboBox_activated(int index)
{
    if (index > 0) {
        QString filePath = ui->comboBox->itemData(index).toString();
        player->setMedia(QUrl::fromLocalFile(filePath));
    }
}


void Video_Player::updatePosition(qint64 position)
{

    static QElapsedTimer timer;
    static qint64 lastPosition = 0;

    if(timer.elapsed() > 1000) { // 每秒检查一次
        qreal fps = (position - lastPosition) / (timer.restart() / 1000.0);
        qDebug() << "Current playback rate:" << fps << "bytes/ms";
        lastPosition = position;
    }
    ui->horizontalSlider->setValue(position);

    QTime currentTime(0, 0, 0);
    currentTime = currentTime.addMSecs(position);
    QTime totalTime(0, 0, 0);
    totalTime = totalTime.addMSecs(player->duration());

    ui->Filter->setText(currentTime.toString("hh:mm:ss") + " / " + totalTime.toString("hh:mm:ss"));
}

void Video_Player::updateDuration(qint64 duration)
{
    ui->horizontalSlider->setRange(0, duration);
}

void Video_Player::setPosition(int position)
{
    player->setPosition(position);
}


void Video_Player::on_delete_Button_clicked()
{
    // 1. 获取当前选中的视频路径
    QString videoPath = ui->comboBox->currentData().toString();

    // 2. 检查路径是否有效
    if (videoPath.isEmpty()) {
        QMessageBox::warning(this, "警告", "未选择视频文件！");
        return;
    }

    // 3. 弹出确认对话框
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "确认删除",
                                QString("确定要删除以下视频文件吗？\n%1").arg(videoPath),
                                QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) return;

    // 4. 删除文件
    QFile file(videoPath);
    if (file.remove()) {
        // 4.1 从comboBox中移除该项
        int currentIndex = ui->comboBox->currentIndex();
        ui->comboBox->removeItem(currentIndex);

        // 4.2 显示成功消息
        QMessageBox::information(this, "成功", "视频文件已删除");

        // 4.3 修正：检查当前播放的视频（使用canonicalUrl()替代request().url()）
        if (player->media().canonicalUrl() == QUrl::fromLocalFile(videoPath)) {
            player->stop();
        }
    } else {
        // 5. 删除失败处理
        QMessageBox::critical(this, "错误",
                            QString("文件删除失败！\n错误: %1").arg(file.errorString()));
    }
}
