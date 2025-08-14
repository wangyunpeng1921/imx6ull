#include "photo_view.h"
#include "ui_photo_view.h"

Photo_view::Photo_view(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Photo_view)
{
    ui->setupUi(this);
    loadPhotos();

}

Photo_view::~Photo_view()
{
    delete ui;
}

void Photo_view::on_returnButton_clicked()
{
    emit returnToMain();
    //deleteLater();
    //this-hide();
}

void Photo_view::on_Last_photo_Button_clicked()
{
    if(photoList.isEmpty()) {
        ui->photoLabel->setText("没有照片");
        currentIndex = -1;
        return;
    }

    // 反向循环逻辑
    currentIndex = (currentIndex - 1 + photoList.size()) % photoList.size();
    showCurrentPhoto();

}

void Photo_view::on_Next_photo_Button_clicked()
{
    if(photoList.isEmpty()) {
        ui->photoLabel->setText("没有照片");
        currentIndex = -1;
        return;
    }

    // 循环逻辑
    currentIndex = (currentIndex + 1) % photoList.size();
    showCurrentPhoto();
}
void Photo_view::loadPhotos(const QString &path)
{
    QDir dir(path);
    photoList = dir.entryInfoList(QStringList() << "*g", QDir::Files);

    if(!photoList.isEmpty()) {
        currentIndex = 0;
        showCurrentPhoto();
    }

}

void Photo_view::showCurrentPhoto()
{
    if(currentIndex >= 0 && currentIndex < photoList.size()) {
        QPixmap originalPix(photoList.at(currentIndex).absoluteFilePath());
        QSize labelSize = ui->photoLabel->size();

        // 计算缩放后的尺寸，保持宽高比
        QPixmap scaledPix = originalPix.scaled(labelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

        // 创建一个与label同大小的透明pixmap
        QPixmap finalPix(labelSize);
        finalPix.fill(Qt::transparent);

        // 在透明pixmap上绘制居中图片
        QPainter painter(&finalPix);
        int x = (labelSize.width() - scaledPix.width()) / 2;
        int y = (labelSize.height() - scaledPix.height()) / 2;
        painter.drawPixmap(x, y, scaledPix);

        // 设置到label
        ui->photoLabel->setPixmap(finalPix);

        // 显示文件名
        QString fileName = photoList.at(currentIndex).fileName();
        ui->label->setText(fileName);
        ui->label->setAlignment(Qt::AlignCenter);
    }
}

void Photo_view::on_deleteButton_clicked()
{
    if(currentIndex >= 0 && currentIndex < photoList.size()) {
        // 获取当前文件信息
        QFileInfo currentFile = photoList.at(currentIndex);

        // 创建自定义样式的消息框
        QMessageBox msgBox;
        msgBox.setWindowTitle("确认删除");
        msgBox.setText("确定要删除 " + currentFile.fileName() + " 吗？");
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        msgBox.setDefaultButton(QMessageBox::No);

        // 设置纯白色背景样式
        msgBox.setStyleSheet("QMessageBox { background-color: white; }"
                            "QLabel { color: black; }"
                            "QPushButton { background-color: #f0f0f0; color: black; }");

        // 显示消息框并等待用户响应
        int reply = msgBox.exec();

        if(reply == QMessageBox::Yes) {
            QFile file(currentFile.absoluteFilePath());
            if(file.remove()) {
                photoList.removeAt(currentIndex);

                if(currentIndex >= photoList.size()) {
                    currentIndex = photoList.size() - 1;
                }

                if(!photoList.isEmpty()) {
                    showCurrentPhoto();
                } else {
                    ui->photoLabel->clear();
                    ui->photoLabel->setText("没有照片");
                    currentIndex = -1;
                }


                // 成功删除提示框（同样设置为白色背景）
                QMessageBox successMsg;
                successMsg.setWindowTitle("成功");
                successMsg.setText("照片已删除");
                successMsg.setStyleSheet("QMessageBox { background-color: white; }"
                                       "QLabel { color: black; }");
                successMsg.exec();
            } else {
                QMessageBox errorMsg;
                errorMsg.setWindowTitle("错误");
                errorMsg.setText("删除照片失败: " + file.errorString());
                errorMsg.setStyleSheet("QMessageBox { background-color: white; }"
                                     "QLabel { color: black; }");
                errorMsg.exec();
            }
        }
    } else {
        QMessageBox warningMsg;
        warningMsg.setWindowTitle("警告");
        warningMsg.setText("没有可删除的照片");
        warningMsg.setStyleSheet("QMessageBox { background-color: white; }"
                               "QLabel { color: black; }");
        warningMsg.exec();
    }
}
