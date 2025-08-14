#include "weather_ui.h"
#include "ui_weather_ui.h"

Weather_ui::Weather_ui(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Weather_ui)
{
    ui->setupUi(this);

    manager = new QNetworkAccessManager(this);
}

Weather_ui::~Weather_ui()
{
    delete ui;
}

void Weather_ui::on_returnButton_clicked()
{
    emit returnToMain();
    this->hide();
}


void Weather_ui::on_getweathor_button_clicked()
{
    // 1. 初始化UI状态
    ui->textEdit->clear();
    ui->textEdit->append("正在获取西安天气数据...");
    //ui->getweathor_button->setEnabled(false);

    // 2. 准备请求参数
    QString apiUrl = "http://apis.juhe.cn/simpleWeather/query";
    QUrl url(apiUrl);
    QUrlQuery query;
    query.addQueryItem("key", "5610a1c2393213c7aaca31d7453a32a8");
    query.addQueryItem("city", "西安");
    url.setQuery(query);

    // 3. 发送GET请求
    QNetworkReply *reply = manager->get(QNetworkRequest(url));

    // 4. 处理响应
    connect(reply, &QNetworkReply::finished, [=]() {
        // 确保资源释放
        QScopedPointer<QNetworkReply> replyGuard(reply);
        ui->getweathor_button->setEnabled(true);

        if (reply->error() != QNetworkReply::NoError) {
            ui->textEdit->append("网络错误: " + reply->errorString());
            return;
        }

        // 读取并解析JSON数据
        QByteArray data = reply->readAll();
        QString jsonStr = QString::fromUtf8(data);
        QVariantMap json;

        // 解析JSON数据
        {
            // 检查是否查询成功
            int reasonStart = jsonStr.indexOf("\"reason\":\"") + 10;
            int reasonEnd = jsonStr.indexOf("\"", reasonStart);

            if (reasonStart > 0 && jsonStr.mid(reasonStart, reasonEnd-reasonStart) != "查询成功!") {
                ui->textEdit->append("数据解析失败");
                return;
            }

            // 解析实时天气
            QVariantMap realtime;
            auto getJsonValue = [](const QString &jsonStr, const QString &key, const QString &parentKey = "") {
                QString pattern = QString("\"%1\":\"").arg(key);
                if (!parentKey.isEmpty()) {
                    pattern = QString("\"%1\":\\s*\\{[^\\}]*\"%2\":\"").arg(parentKey).arg(key);
                }

                QRegExp rx(pattern);
                int pos = rx.indexIn(jsonStr);
                if (pos == -1) return QString("");

                int start = pos + rx.matchedLength();
                int end = jsonStr.indexOf("\"", start);
                return jsonStr.mid(start, end-start);
            };

            realtime["temperature"] = getJsonValue(jsonStr, "temperature", "realtime");
            realtime["humidity"] = getJsonValue(jsonStr, "humidity", "realtime");
            realtime["info"] = getJsonValue(jsonStr, "info", "realtime");
            realtime["direct"] = getJsonValue(jsonStr, "direct", "realtime");
            realtime["power"] = getJsonValue(jsonStr, "power", "realtime");
            realtime["aqi"] = getJsonValue(jsonStr, "aqi", "realtime");
            json["realtime"] = realtime;

            // 解析未来天气
            QVariantList future;
            int futureStart = jsonStr.indexOf("\"future\":[") + 10;
            int futureEnd = jsonStr.indexOf("]", futureStart);
            QString futureStr = jsonStr.mid(futureStart, futureEnd-futureStart);

            int pos = 0;
            while ((pos = futureStr.indexOf("{", pos)) != -1) {
                int end = futureStr.indexOf("}", pos);
                QString dayStr = futureStr.mid(pos, end-pos+1);

                QVariantMap day;
                day["date"] = getJsonValue(dayStr, "date");
                day["weather"] = getJsonValue(dayStr, "weather");
                day["temperature"] = getJsonValue(dayStr, "temperature");
                day["direct"] = getJsonValue(dayStr, "direct");

                future.append(day);
                pos = end + 1;
            }
            json["future"] = future;
        }

        if (json.isEmpty()) {
            ui->textEdit->append("数据解析失败");
            return;
        }

        // 显示实时天气
        QVariantMap realtime = json["realtime"].toMap();
        QString weatherInfo = QString(
            "【西安实时天气】\n"
            "天气状况: %1\n"
            "当前温度: %2℃\n"
            "湿度: %3%\n"
            "风向: %4 %5\n"
            "空气质量: %6\n"
            "更新时间: %7\n\n"
            "【未来五天预报】\n"
        ).arg(
            realtime["info"].toString(),
            realtime["temperature"].toString(),
            realtime["humidity"].toString(),
            realtime["direct"].toString(),
            realtime["power"].toString(),
            realtime["aqi"].toString(),
            QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")
        );

        // 添加未来天气预报
        QVariantList future = json["future"].toList();
        foreach (const QVariant &day, future) {
            QVariantMap dayInfo = day.toMap();
            weatherInfo += QString(
                "%1: %2 温度: %3  %4\n"
            ).arg(
                dayInfo["date"].toString(),
                dayInfo["weather"].toString(),
                dayInfo["temperature"].toString(),
                dayInfo["direct"].toString()
            );
        }

        ui->textEdit->setPlainText(weatherInfo);
    });


}
