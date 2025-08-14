#ifndef WEATHER_UI_H
#define WEATHER_UI_H

#include <QWidget>
#include <QPlainTextEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrlQuery>
#include <QScopedPointer>
#include <QTime>

#include <QTcpSocket>
#include <QHostAddress>

#include <QNetworkInterface>  // 必须添加
#include <QNetworkAddressEntry>

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>

#include <QTextEdit>


#include <QTimer>
namespace Ui {
class Weather_ui;
}

class Weather_ui : public QWidget
{
    Q_OBJECT

public:
    explicit Weather_ui(QWidget *parent = nullptr);
    ~Weather_ui();

private:
    Ui::Weather_ui *ui;
    QNetworkAccessManager *manager;

    void handleWeatherResponse();

    QVariantMap parseJsonData(const QByteArray &data);
    QString getJsonValue(const QString &jsonStr, const QString &key, const QString &parentKey = "");

signals:
    void returnToMain();  // 添加返回信号
private slots:
    void on_returnButton_clicked();
    void on_getweathor_button_clicked();

};

#endif // WEATHER_UI_H
