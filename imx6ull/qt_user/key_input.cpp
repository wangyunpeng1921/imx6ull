#include "key_input.h"
#include "ui_key_input.h"

Key_input::Key_input(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Key_input)
{
    ui->setupUi(this);

    m_led1 = ui->led_1;
    m_led2 = ui->led_2;

    // 初始化键值映射
    m_keyMap = {
        {3, "KEY_3"},  // code=3对应KEY_3
        // 可以添加更多按键映射
    };

    // 初始化定时器
    m_readTimer = new QTimer(this);
    m_keyTimer = new QTimer(this);
    m_keyTimer->setSingleShot(true);

    connect(m_readTimer, &QTimer::timeout, this, &Key_input::checkKeyEvents);
    connect(m_keyTimer, &QTimer::timeout, this, &Key_input::handleTimerTimeout);


}

Key_input::~Key_input()
{
    if (m_fd_key1 >= 0) {
        ::close(m_fd_key1);
    }
    if (m_fd_led1 >= 0) {
        ::close(m_fd_led1);
    }
    if (m_fd_led2 >= 0) {
        ::close(m_fd_led2);
    }
    delete ui;
}

void Key_input::appendEventMessage(const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    ui->textEdit->append(QString("[%1] %2").arg(timestamp).arg(message));
}

void Key_input::on_returnButton_clicked()
{
    emit returnToMain();
    this->hide();
}

void Key_input::on_Get_key_input_thing_button_clicked()
{

    // 打开输入设备
    m_fd_key1 = open(m_path_key1.toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK);
    if (m_fd_key1 < 0) {
        ui->textEdit->append("无法打开输入设备event3");
        return;
    }

    m_fd_led1 = open(m_path_led1.toLocal8Bit().constData(), O_RDWR | O_NONBLOCK);
    if (m_fd_led1 < 0) {
        ui->textEdit->append("无法打开输出设备led0");
        return;
    }

    m_fd_led2 = open(m_path_led2.toLocal8Bit().constData(), O_RDWR | O_NONBLOCK);
    if (m_fd_led2 < 0) {
        ui->textEdit->append("无法打开输出设备led1");
        return;
    }
    // 清空显示
    ui->textEdit->clear();
    ui->textEdit->append("已经打开输入设备event3");
    ui->textEdit->append("已经打开输出设备led0");
    ui->textEdit->append("已经打开输出设备led0");
    // 启动读取定时器
    m_readTimer->start(20); // 每20ms检查一次
}

void Key_input::checkKeyEvents()
{
    struct input_event ev;
    while (read(m_fd_key1, &ev, sizeof(ev)) > 0) {
        if (ev.type == EV_KEY) {
            if (ev.value == 1) { // 按键按下
                handleKeyPress(ev.code);
            } else if (ev.value == 0) { // 按键释放
                handleKeyRelease(ev.code);
            }
        }
    }
}

void Key_input::handleKeyPress(int code)
{
    if (code != m_lastKeyCode) {
        // 新按键按下，重置状态
        resetKeyState();
        m_lastKeyCode = code;
    }

    if (m_keyStatus == 0) { // 空闲状态
        m_keyStatus = 1; // 第一次按下
        m_keyTimer->start(LONG_PRESS_TIME);
        //appendEventMessage(QString("按键 %1 按下").arg(m_keyMap.value(code, QString("未知(%1)").arg(code))));



    }
    else if (m_keyStatus == 10) { // 第一次释放状态  -------按键双击
        //appendEventMessage(QString("按键 %1 双击").arg(m_keyMap.value(code, QString("未知(%1)").arg(code))));
        led2_status = 0;
        if (write(m_fd_led2, &led2_status, 1) != 1) {
            ui->textEdit->append("Failed to control LED2");
        }
        m_led2->setStyleSheet(
            "background-color: rgb(0,0,0);"
            "width: 100px;"
            "height: 100px;"
            "border-radius: 50px;"
        );
        ui->textEdit->append("set LED2 as close");


        m_keyTimer->stop();
        m_keyStatus = 0; // 重置状态
    }
}

void Key_input::handleKeyRelease(int code)
{
    if (m_keyStatus == 1) { // 第一次按下状态
        m_keyStatus = 10; // 第一次释放
        m_keyTimer->start(SINGLE_CLICK_TIME);
        //appendEventMessage(QString("按键 %1 释放").arg(m_keyMap.value(code, QString("未知(%1)").arg(code))));
    }
    else if (m_keyStatus == 11) { // 长按中状态
        ui->textEdit->append("按键长按结束");
        m_keyTimer->stop();
        m_keyStatus = 0; // 重置状态
    }
}

void Key_input::handleTimerTimeout()
{
    if (m_keyStatus == 1) { // 第一次按下超时
        m_keyStatus = 11; // 长按中
        ui->textEdit->append("按键长按开始");
        m_keyTimer->start(LONG_PRESS_REPEAT_TIME);
    }
    else if (m_keyStatus == 10) { // 第一次释放超时
        //appendEventMessage(QString("按键 %1 单击").arg(m_keyMap.value(m_lastKeyCode, QString("未知(%1)").arg(m_lastKeyCode))));
        led2_status = 1;
        if (write(m_fd_led2, &led2_status, 1) != 1) {
            ui->textEdit->append("Failed to control LED2");
            return ;
        }
        m_led2->setStyleSheet(
            "background-color: red;"
            "width: 100px;"
            "height: 100px;"
            "border-radius: 50px;"
        );
        ui->textEdit->append("set LED2 as open");


        m_keyStatus = 0; // 重置状态
    }
    else if (m_keyStatus == 11) { // 长按中重复
        //appendEventMessage(QString("按键 %1 正在长按").arg(m_keyMap.value(m_lastKeyCode, QString("未知(%1)").arg(m_lastKeyCode))));
        led2_status = 1;
        if (write(m_fd_led2, &led2_status, 1) != 1) {
            ui->textEdit->append("Failed to control LED2");
            return ;
        }
        m_led2->setStyleSheet(
            "background-color: red;"
            "width: 100px;"
            "height: 100px;"
            "border-radius: 50px;"
        );

        led2_status = 0;
        if (write(m_fd_led2, &led2_status, 1) != 1) {
            ui->textEdit->append("Failed to control LED2");
        }
        m_led2->setStyleSheet(
            "background-color: rgb(0,0,0);"
            "width: 100px;"
            "height: 100px;"
            "border-radius: 50px;"
        );


        m_keyTimer->start(LONG_PRESS_REPEAT_TIME);
    }
}

void Key_input::resetKeyState()
{
    m_keyTimer->stop();
    m_keyStatus = 0;
    m_lastKeyCode = 0;
}

void Key_input::on_End_get_button_clicked()
{
    if (m_fd_key1 >= 0) {
        ::close(m_fd_key1);
    }
    if (m_fd_led1 >= 0) {
        ::close(m_fd_led1);
    }
    if (m_fd_led2 >= 0) {
        ::close(m_fd_led2);
    }

    m_led1->setStyleSheet(
        "background-color: rgb(139,255,89);"
        "width: 100px;"
        "height: 100px;"
        "border-radius: 50px;"
    );

    m_led2->setStyleSheet(
        "background-color: rgb(139,255,89);"
        "width: 100px;"
        "height: 100px;"
        "border-radius: 50px;"
    );

    // 清空显示
    ui->textEdit->clear();
    ui->textEdit->append("已经关闭输入设备event3");
    ui->textEdit->append("已经关闭输出设备led0");
    ui->textEdit->append("已经关闭输出设备led0");
    m_readTimer->stop();
}

void Key_input::on_key1_Button_clicked()
{
    if (m_fd_led1 < 0) {
        qDebug() << "LED1 device not opened!";
        return;
    }

    if(led1_status==0)
    {
        led1_status = 1;
        if (write(m_fd_led1, &led1_status, 1) != 1) {
            ui->textEdit->append("Failed to control LED1");
            return ;
        }
        m_led1->setStyleSheet(
            "background-color: red;"
            "width: 100px;"
            "height: 100px;"
            "border-radius: 50px;"
        );
        ui->textEdit->append("set LED1 as open");
    }
    else
    {
        led1_status = 0;
        if (write(m_fd_led1, &led1_status, 1) != 1) {
            ui->textEdit->append("Failed to control LED1");
        }
        m_led1->setStyleSheet(
            "background-color: rgb(0,0,0);"
            "width: 100px;"
            "height: 100px;"
            "border-radius: 50px;"
        );
        ui->textEdit->append("set LED1 as close");
    }

}

void Key_input::on_key2_Button_clicked()
{
    if (m_fd_led2 < 0) {
        qDebug() << "LED2 device not opened!";
        return;
    }

    if(led2_status==0)
    {
        led2_status = 1;
        if (write(m_fd_led2, &led2_status, 1) != 1) {
            ui->textEdit->append("Failed to control LED2");
            return ;
        }
        m_led2->setStyleSheet(
            "background-color: red;"
            "width: 100px;"
            "height: 100px;"
            "border-radius: 50px;"
        );
        ui->textEdit->append("set LED2 as open");
    }
    else
    {
        led2_status = 0;
        if (write(m_fd_led2, &led2_status, 1) != 1) {
            ui->textEdit->append("Failed to control LED2");
        }
        m_led2->setStyleSheet(
            "background-color: rgb(0,0,0);"
            "width: 100px;"
            "height: 100px;"
            "border-radius: 50px;"
        );
        ui->textEdit->append("set LED2 as close");
    }
}
