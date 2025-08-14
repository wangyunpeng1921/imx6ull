#include "adc_handle.h"
#include "ui_adc_handle.h"
#include <QDebug>
adc_handle::adc_handle(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::adc_handle)
{
    ui->setupUi(this);
    
    
    // 创建LCDNumber组件
    scaleLCD = ui->scalel;
    voltage3LCD = ui->voltage_1;
    voltage4LCD = ui->voltage_2;
    
    // 设置LCDNumber属性
    scaleLCD->setDigitCount(8);      // 设置显示位数
    scaleLCD->setSegmentStyle(QLCDNumber::Flat); // 设置显示样式
    voltage3LCD->setDigitCount(9);
    voltage3LCD->setSegmentStyle(QLCDNumber::Flat);
    voltage4LCD->setDigitCount(9);
    voltage4LCD->setSegmentStyle(QLCDNumber::Flat);


    // 初始化3x3矩阵Label，关联UI设计器中的控件
    voltageMatrix[0][0] = ui->label_11;
    voltageMatrix[0][1] = ui->label_12;
    voltageMatrix[0][2] = ui->label_13;
    voltageMatrix[1][0] = ui->label_21;
    voltageMatrix[1][1] = ui->label_22;
    voltageMatrix[1][2] = ui->label_23;
    voltageMatrix[2][0] = ui->label_31;
    voltageMatrix[2][1] = ui->label_32;
    voltageMatrix[2][2] = ui->label_33;
    

    // 初始化定时器
    dataUpdateTimer = new QTimer(this);

    // 连接信号槽
    connect(dataUpdateTimer, &QTimer::timeout, this, [this](){
        get_adc_handle_data();
    });


}

adc_handle::~adc_handle()
{
    delete ui;
}

void adc_handle::on_returnButton_clicked()
{
    emit returnToMain();  // 发射返回主界面信号
    this->hide();        // 隐藏副界面
}


void adc_handle::show_adc_handle_ui()
{
    this->show();  // 显示主界面
}

void adc_handle::on_begin_button_clicked()
{
    dataUpdateTimer->start(100);
}
void adc_handle::on_end_begin_clicked()
{
    dataUpdateTimer->stop();
}

void adc_handle::get_adc_handle_data()
{
    // 定义文件路径
    const QString basePath = "/sys/bus/iio/devices/iio:device0/";
    const QString scalePath = basePath + "in_voltage_scale";
    const QString raw3Path = basePath + "in_voltage3_raw";
    const QString raw4Path = basePath + "in_voltage4_raw";

    // 1. 读取电压比例系数
    double voltageScale = 0.0;
    QFile scaleFile(scalePath);
    if (scaleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&scaleFile);
        in >> voltageScale;
        scaleFile.close();
    } else {
        qWarning() << "无法打开电压比例文件:" << scalePath;
        return;
    }

    // 2. 读取通道3原始值
    int rawValue3 = 0;
    QFile raw3File(raw3Path);
    if (raw3File.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&raw3File);
        in >> rawValue3;
        raw3File.close();
    } else {
        qWarning() << "无法打开通道3原始值文件:" << raw3Path;
        return;
    }

    // 3. 读取通道4原始值
    int rawValue4 = 0;

    QFile raw4File(raw4Path);
    if (raw4File.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&raw4File);
        in >> rawValue4;
        raw4File.close();
    } else {
        qWarning() << "无法打开通道4原始值文件:" << raw4Path;
        return;
    }


    // 4. 计算实际电压值
    double voltage3 = rawValue3 * voltageScale / 1000.0; // 转换为伏特
    double voltage4 = rawValue4 * voltageScale / 1000.0; // 转换为伏特

    if(init_flag==0)
    {

        /*   ​​P0​​	1.0	初始估计误差协方差	0.1~10	若初始估计不准可增大（如10.0），若确信初始值准确可减小（如0.1）
             ​​Q​​	0.01	过程噪声协方差（系统噪声）	0.001~0.1	电压波动大时增大（如0.1），稳定时减小（如0.001）
             ​​R​​	0.1	测量噪声协方差（传感器噪声）	0.01~1.0	根据ADC噪声调整（噪声大则增大，噪声小则减小）
        */

        KalmanInit(&m_kf,voltage4,5.0,0.01,0.5);  // x0=初始电压, P0=1, Q=0.01, R=0.1
        init_flag++;
    }
    // 卡尔曼滤波更新
    voltage4 = KalmanUpdate(&m_kf,voltage4);

    // 更新LCDNumber显示
     scaleLCD->display(QString::number(voltageScale, 'f', 6)); // 显示4位小数
     voltage3LCD->display(QString::number(voltage3, 'f', 5) + " V"); // 显示3位小数
     voltage4LCD->display(QString::number(voltage4, 'f', 5) + " V"); // 显示3位小数

     // 可选：设置显示颜色
     QPalette palette;
     palette.setColor(QPalette::Normal, QPalette::WindowText, Qt::blue);
     scaleLCD->setPalette(palette);

     palette.setColor(QPalette::Normal, QPalette::WindowText, Qt::blue);
     voltage3LCD->setPalette(palette);

     palette.setColor(QPalette::Normal, QPalette::WindowText, Qt::blue);
     voltage4LCD->setPalette(palette);


/*
    // 5. 输出结果（可根据需要修改为存储到成员变量）
    qDebug() << "电压比例系数:" << voltageScale;
    qDebug() << "通道3 - 原始值:" << rawValue3 << "电压:" << voltage3 << "V";
    qDebug() << "通道4 - 原始值:" << rawValue4 << "电压:" << voltage4 << "V";

    */

     // 计算矩阵坐标 (将0-3.3V映射到0-2)
     int x = static_cast<int>((3.3 - voltage3) / 3.3 * 2 + 0.5); // 列索引
     int y = static_cast<int>((voltage4) / 3.3 * 2 + 0.5); // 行索引

     // 确保坐标在0-2范围内
     x = qBound(0, x, 2);
     y = qBound(0, y, 2);

     // 更新矩阵Label颜色
     updateVoltageMatrix(x, y);

}
// 新增函数：更新电压矩阵显示
void adc_handle::updateVoltageMatrix(int activeX, int activeY)
{
    for(int i = 0; i < 3; i++) {
        for(int j = 0; j < 3; j++) {
            if(i == activeX && j == activeY) {
                // 激活的Label显示红色
                voltageMatrix[i][j]->setStyleSheet(
                    "background-color: red;");
            } else {
                // 其他Label显示蓝色
                voltageMatrix[i][j]->setStyleSheet(
                    "background-color:rgb(139, 255, 89);");
            }
        }
    }
}


// 初始化卡尔曼滤波器
void adc_handle::KalmanInit(KalmanFilter *kf, float x0, float P0, float Q, float R) {
    kf->x = x0;
    kf->P = P0;
    kf->Q = Q;
    kf->R = R;
    kf->K = 0;
}

float adc_handle::KalmanUpdate(KalmanFilter *kf, float z) {
    // 1. 预测
    float x_pred = kf->x;           // 状态预测（假设电压不变）
    float P_pred = kf->P + kf->Q;   // 预测误差协方差

    // 2. 更新
    kf->K = P_pred / (P_pred + kf->R);  // 卡尔曼增益
    kf->x = x_pred + kf->K * (z - x_pred);  // 更新状态估计
    kf->P = (1 - kf->K) * P_pred;      // 更新误差协方差

    return kf->x;
}
