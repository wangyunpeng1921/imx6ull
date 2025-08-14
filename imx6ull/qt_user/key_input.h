#ifndef KEY_INPUT_H
#define KEY_INPUT_H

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

namespace Ui {
class Key_input;
}


class Key_input : public QWidget
{
    Q_OBJECT

public:
    explicit Key_input(QWidget *parent = nullptr);
    ~Key_input();

private slots:
    void on_returnButton_clicked();
    void on_Get_key_input_thing_button_clicked();
    void checkKeyEvents();
    void handleTimerTimeout();

    void on_End_get_button_clicked();

    void on_key1_Button_clicked();

    void on_key2_Button_clicked();

private:
    Ui::Key_input *ui;
    QString m_path_key1 = "/dev/input/event3";
    int m_fd_key1 = -1;
    QString m_path_led1 = "/dev/wyp_led0";
    int m_fd_led1 = -1;
    QString m_path_led2 = "/dev/wyp_led1";
    int m_fd_led2 = -1;
    QTimer *m_readTimer;
    QTimer *m_keyTimer;
    QMap<int, QString> m_keyMap;

    char led1_status=0,led2_status=0;

    QLabel *m_led1,*m_led2;


    // 按键状态机相关变量
    int m_lastKeyCode = 0;
    int m_keyStatus = 0; // 0:空闲, 1:第一次按下, 10:第一次释放, 11:长按中


    // 时间参数(毫秒)
    const int LONG_PRESS_TIME = 800;
    const int SINGLE_CLICK_TIME = 200;
    const int LONG_PRESS_REPEAT_TIME = 100;

    void handleKeyPress(int code);
    void handleKeyRelease(int code);
    void resetKeyState();
    void appendEventMessage(const QString &message);

signals:
    void returnToMain();
};

#endif // KEY_INPUT_H
