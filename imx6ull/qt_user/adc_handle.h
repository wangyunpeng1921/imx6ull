#ifndef ADC_HANDLE_H
#define ADC_HANDLE_H

#include <QWidget>
#include <QTimer>
#include <QFile>
#include <QLCDNumber>
#include <QLabel>

namespace Ui {

class adc_handle;
}

class adc_handle : public QWidget
{
    Q_OBJECT

public:
    explicit adc_handle(QWidget *parent = nullptr);

    typedef struct {
        float x;    // 状态估计（电压值）
        float P;    // 估计误差协方差
        float Q;    // 过程噪声协方差
        float R;    // 测量噪声协方差
        float K;    // 卡尔曼增益
    }KalmanFilter;

    void show_adc_handle_ui();

    KalmanFilter m_kf;

    void KalmanInit(KalmanFilter *kf, float x0, float P0, float Q, float R);
    float KalmanUpdate(KalmanFilter *kf, float z);

    ~adc_handle();

private:
    Ui::adc_handle *ui;
    QTimer *dataUpdateTimer;

    QLabel *voltageMatrix[3][3]; // 3x3矩阵Label

    QLCDNumber *scaleLCD;    // 显示电压比例
    QLCDNumber *voltage3LCD; // 显示通道3电压
    QLCDNumber *voltage4LCD; // 显示通道4电压
    int init_flag = 0;


signals:
    void returnToMain();  // 添加返回信号
private slots:
    void on_returnButton_clicked();



    void get_adc_handle_data();
    void updateVoltageMatrix(int activeX, int activeY);


    void on_begin_button_clicked();
    void on_end_begin_clicked();
};

#endif // ADC_HANDLE_H
