#ifndef PHOTO_VIEW_H
#define PHOTO_VIEW_H

#include <QWidget>
#include <QTextEdit>
#include <QDir>
#include <QFileInfoList>
#include <QLabel>
#include <QDebug>
#include <QMessageBox>
#include <QPainter>

namespace Ui {
class Photo_view;
}

class Photo_view : public QWidget
{
    Q_OBJECT

public:
    explicit Photo_view(QWidget *parent = nullptr);
    ~Photo_view();
    void loadPhotos(const QString &path = "/mnt/screen_Shot_photo/"); // 加载指定目录照片

private slots:
    void on_returnButton_clicked();

    void on_Last_photo_Button_clicked();

    void on_Next_photo_Button_clicked();

    void on_deleteButton_clicked();

private:
    Ui::Photo_view *ui;
    QFileInfoList photoList;      // 照片列表
    int currentIndex = -10;             // 当前索引

    void showCurrentPhoto();      // 显示当前照片

signals:
    void returnToMain();  // 添加返回信号
};

#endif // PHOTO_VIEW_H
