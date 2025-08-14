#ifndef VIDEO_PLAYER_H
#define VIDEO_PLAYER_H

#include <QWidget>
#include <QComboBox>
#include <QFileDialog>
#include <QDir>
#include <QDebug>
#include <QLabel>
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QVBoxLayout>
#include <QTime>
#include <QSurfaceFormat>
#include <QOpenGLContext>
#include <QOpenGLWidget>
#include <QElapsedTimer>
#include <QMediaContent>
#include <QMessageBox>
#include <QNetworkConfigurationManager>  // 添加网络配置支持
#include <QMediaPlayer>

namespace Ui {
class Video_Player;
}

class Video_Player : public QWidget
{
    Q_OBJECT

public:
    explicit Video_Player(QWidget *parent = nullptr);
    ~Video_Player();

private slots:
    void on_returnButton_clicked();

    void on_player_Button_clicked();

    void on_pause_Button_clicked();

    void on_stop_Button_clicked();

    void on_comboBox_activated(int index);

    void updatePosition(qint64 position);
    void updateDuration(qint64 duration);
    void setPosition(int position);

    void on_delete_Button_clicked();

signals:
    void returnToMain();  // 添加返回信号

private:
    Ui::Video_Player *ui;
    QMediaPlayer *player;
    QVideoWidget *videoWidget;
    void setupPlayer();
    void loadVideoFiles();  // 新增方法

    void setupFFmpegEnv();
    void handlePlayerError(QMediaPlayer::Error error);
};

#endif // VIDEO_PLAYER_H
