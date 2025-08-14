#ifndef KEYLISTENER_H
#define KEYLISTENER_H

#include <QObject>
#include <QFile>
#include <QSocketNotifier>
#include <linux/input.h>

class KeyListener : public QObject {
    Q_OBJECT
public:
    explicit KeyListener(QObject *parent = nullptr);
    ~KeyListener();

signals:
    void keyPressed(int code);  // 按键按下信号

public slots:
    void startListening();


private:
    QFile m_inputDevice;
    QSocketNotifier *m_notifier;
    QString m_path_screen_shot_key = "/dev/input/event4";
    int m_fd_screen_shot_key = -1;
};




#endif // KEYLISTENER_H
