#include "keylistener.h"
#include <unistd.h>
#include <fcntl.h>
#include <QDebug>

KeyListener::KeyListener(QObject *parent) : QObject(parent),m_fd_screen_shot_key(-1) {
    // 打开输入设备
    m_fd_screen_shot_key = open(m_path_screen_shot_key.toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK);
    if (m_fd_screen_shot_key < 0) {
        //qDebug("无法打开输入设备");
        return;
    }
    //qDebug("输入设备打开成功");

    m_notifier = new QSocketNotifier(m_fd_screen_shot_key, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &KeyListener::startListening);
}


void KeyListener::startListening() {
    struct input_event ev;
    ssize_t bytesRead = read(m_fd_screen_shot_key, &ev, sizeof(ev));

    if (bytesRead == -1) {
        //qDebug() << "读取错误:" << strerror(errno);
        return;
    } else if (bytesRead != sizeof(ev)) {
        //qDebug() << "数据不完整，期望字节:" << sizeof(ev) << "实际字节:" << bytesRead;
        return;
    }

    //qDebug() << "事件类型:" << ev.type << "值:" << ev.value << "键码:" << ev.code;
    if (ev.type == EV_KEY && ev.value == 1) {
        //qDebug("检测到按键按下，发送信号");
        emit keyPressed(ev.code);
    }
}

KeyListener::~KeyListener() {
    if (m_fd_screen_shot_key >= 0) {
        close(m_fd_screen_shot_key);
        //qDebug("输入设备已关闭");
    }
    delete m_notifier;
}
