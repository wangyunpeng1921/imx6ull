#include "opencv_test.h"
#include "ui_opencv.h"

opencv::opencv(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::opencv)
{
    ui->setupUi(this);
}

opencv::~opencv()
{
    delete ui;
}

void opencv::on_returnButton_clicked()
{
    emit returnToMain();
    this->hide();
}
