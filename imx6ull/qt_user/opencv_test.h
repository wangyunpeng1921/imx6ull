#ifndef OPENCV_H
#define OPENCV_H

#include <QWidget>

namespace Ui {
class opencv;
}

class opencv : public QWidget
{
    Q_OBJECT

public:
    explicit opencv(QWidget *parent = nullptr);
    ~opencv();

private slots:
    void on_returnButton_clicked();

private:
    Ui::opencv *ui;


signals:
    void returnToMain();  // 添加返回信号



};



#endif // OPENCV_H
