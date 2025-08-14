#include "map_ui.h"
#include "ui_map_ui.h"

Map_ui::Map_ui(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Map_ui)
{
    ui->setupUi(this); 

    m_get_serialTimer = new QTimer;
    m_position_x = ui->pocitiom_x;
    m_position_y = ui->pocitiom_y;

    m_position_x->setDigitCount(11);  // 纬度显示
    m_position_y->setDigitCount(11);  // 经度显示（可能多1位整数）

    // 可选：设置显示颜色
    QPalette palette;
    palette.setColor(QPalette::Normal, QPalette::WindowText, Qt::blue);
    m_position_x->setPalette(palette);
    m_position_y->setPalette(palette);



    // 设置显示模式为十进制
    //m_position_x->setMode(QLCDNumber::Dec);
    //m_position_y->setMode(QLCDNumber::Dec);

    // 设置显示的小数点位置
    m_position_x->setSmallDecimalPoint(true);
    m_position_y->setSmallDecimalPoint(true);

    connect(m_get_serialTimer, &QTimer::timeout, this, &Map_ui::get_location);

    connect(this, &Map_ui::locationUpdated, this, &Map_ui::updata_location);

}

Map_ui::~Map_ui()
{
    if (m_fd_serial >= 0) {
        ::close(m_fd_serial);
    }
    delete ui;
}

void Map_ui::on_returnButton_clicked()
{
    emit returnToMain();
    this->hide();
}

void Map_ui::on_Get_locationi_button_clicked()
{
    m_fd_serial = open(m_serial_com.toLocal8Bit().constData(), O_RDWR | O_NONBLOCK);
    if (m_fd_serial < 0) {
        ui->textEdit->append("无法打开串口设备/dev/ttymxc5");
        return;
    }
    else {
        if (tcgetattr(m_fd_serial, &oldtio) != 0) {
            perror("SetupSerial 1");
            return ;
        }
        bzero(&newtio, sizeof(newtio));
        newtio.c_cflag |= CLOCAL | CREAD;  //CLOCAL: 忽略调制解调器控制线,CREAD: 启用接收器
        newtio.c_cflag &= ~CSIZE;          //清除数据位掩码，为设置新数据位做准备
        newtio.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);  //*Input*/禁用规范模式（非规范模式）禁用回显 禁用信号处理
        newtio.c_oflag &= ~OPOST;                            //禁用输出处理（原始输出）
        newtio.c_cflag |= CS8;                   //设置数据位8
        newtio.c_cflag &= ~PARENB;               // 禁用校验
        cfsetispeed(&newtio, B9600);             //设置波特率
        cfsetospeed(&newtio, B9600);             //设置波特率
        newtio.c_cflag &= ~CSTOPB;               // 1位停止位
        newtio.c_cc[VMIN] = 1;                   /* 读数据时的最小字节数 VMIN=1: 至少读取1个字节才返回*/

        newtio.c_cc[VTIME] = 0;                  /* 等待数据的超时时间 VTIME=0: 无限等待数据（阻塞模式）*/
        tcflush(m_fd_serial, TCIFLUSH);                   //刷新和设置新配置
        if((tcsetattr(m_fd_serial, TCSANOW, &newtio)) != 0) {
            ui->textEdit->append("com set error");
            return ;
        }
        ui->textEdit->append("成功打开串口设备/dev/ttymxc5");
    }
    m_get_serialTimer->start(1000);

}

void Map_ui::get_location()
{
    //QMutexLocker locker(&m_serialMutex); // 自动加锁，函数结束时自动解锁
    //ui->textEdit->append("get data");
        int i = 0;
        int iRet;
        char c;
        int start = 0;

        while (1)
        {
            iRet = read(m_fd_serial, &c, 1);
            if (iRet == 1)
            {
                if (c == '$')
                    start = 1;
                if (start)
                {
                    m_location_data.buf[i++] = c;
                }
                if (c == '\n' || c == '\r')
                {
                    updata_location();
                    return ;
                }
            }
            else
            {
                return ;
            }
        }

}
void Map_ui::updata_location()
{
    //QMutexLocker locker(&m_serialMutex); // 自动加锁，函数结束时自动解锁
    char tmp[10];

    if (m_location_data.buf[0] != '$')
        return ;
    else if (strncmp(m_location_data.buf+3, "GGA", 3) != 0)
        return ;
    else if (strstr(m_location_data.buf, ",,,,,"))
    {
        ui->textEdit->append("Place the GPS to open area\n");
        return ;
    }
    else {
        //printf("raw data: %s\n", buf);
        sscanf(m_location_data.buf, "%[^,],%[^,],%[^,],%[^,],%[^,],%[^,]", tmp,
               m_location_data.time,
               m_location_data.Lat,
               m_location_data.ns,
               m_location_data.Lng,
               m_location_data.ew);
        /*
        ui->textEdit->append(QString("Time : %1").arg(m_location_data.time));
        ui->textEdit->append(QString("ns   : %1").arg(m_location_data.ns));
        ui->textEdit->append(QString("ew   : %1").arg(m_location_data.ew));
        */
        ui->textEdit->append("───────────────────────────");
        ui->textEdit->append("原始数据:");
        ui->textEdit->append(QString("Lat  : %1").arg(m_location_data.Lat));
        ui->textEdit->append(QString("Lng  : %1").arg(m_location_data.Lng));

        /* 纬度格式: ddmm.mmmm */
        sscanf(m_location_data.Lat+2, "%f", &m_location_data.fLat);
        m_location_data.fLat = m_location_data.fLat / 60;
        m_location_data.fLat += (m_location_data.Lat[0] - '0')*10 + (m_location_data.Lat[1] - '0');
        /* 经度格式: dddmm.mmmm */
        sscanf(m_location_data.Lng+3, "%f", &m_location_data.fLng);
        m_location_data.fLng = m_location_data.fLng / 60;
        m_location_data.fLng += (m_location_data.Lng[0] - '0')*100 + (m_location_data.Lng[1] - '0')*10 + (m_location_data.Lng[2] - '0');
        //printf("Lng,Lat: %.06f,%.06f\n", fLng, fLat);
        // 3. 格式化显示（保留6位小数）
        m_position_x->display(m_location_data.fLat);
        m_position_y->display(m_location_data.fLng);

        return;
    }

}


void Map_ui::on_End_get_button_clicked()
{
    m_get_serialTimer->stop();
}


void Map_ui::on_Get_real_position_button_clicked()
{
    QNetworkAccessManager *manager = new QNetworkAccessManager(this);
    QString ak = "R0GvjVp3A6OWGMJnZUWJvL8y6j8motYH";

    // 3. 格式化经纬度（避免科学计数法）
    QString latStr = QString::number(m_location_data.fLat, 'f', 6);
    QString lngStr = QString::number(m_location_data.fLng, 'f', 6);
    QUrl url(QString("https://api.map.baidu.com/reverse_geocoding/v3/?output=json&coordtype=wgs84ll&location=%1,%2&ak=%3")
                .arg(latStr).arg(lngStr).arg(ak));

    //qDebug() << "API请求URL：" << url.toString();

    // 4. 配置网络请求（修复SSL握手问题）
    QNetworkRequest request(url);
    QSslConfiguration sslConfig = request.sslConfiguration();
    sslConfig.setPeerVerifyMode(QSslSocket::VerifyNone); // 临时跳过证书验证
    sslConfig.setProtocol(QSsl::TlsV1_2); // 强制使用TLS1.2
    request.setSslConfiguration(sslConfig);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Accept", "*/*");

    // 5. 发送请求并处理响应
    QNetworkReply *reply = manager->get(request);
    QObject::connect(reply, &QNetworkReply::finished, [this, reply]() {
        QScopedPointer<QNetworkReply, QScopedPointerDeleteLater> replyPtr(reply);

        if (reply->error() == QNetworkReply::NoError) {
            QByteArray response = reply->readAll();
            //qDebug() << "API原始响应：" << response;

            QJsonParseError parseError;
            QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);

            if (parseError.error == QJsonParseError::NoError && !doc.isNull()) {
                QJsonObject root = doc.object();
                if (root.contains("status") && root["status"].toInt() == 0) {
                    QJsonObject result = root["result"].toObject();
                    QString address = result["formatted_address"].toString();
                    QJsonObject addrComp = result["addressComponent"].toObject();

                    ui->real_position_show->clear();

                    ui->real_position_show->append(QStringLiteral(
                        "┌───────────────────────────\n"
                        "│ 📍 地址：%1\n"
                        "│ 🏛️ 省份：%2\n"
                        "│ 🏙️ 城市：%3\n"
                        "└───────────────────────────")
                        .arg(address)
                        .arg(addrComp["province"].toString())
                        .arg(addrComp["city"].toString()));
                } else {
                    ui->textEdit->append(QString("API返回错误：%1").arg(root["message"].toString()));
                }
            } else {
                ui->textEdit->append(QString("JSON解析失败：%1").arg(parseError.errorString()));
            }
        } else {
            QString errorMsg = QString("请求失败：%1\n错误详情：%2")
                              .arg(reply->errorString())
                              .arg(QString::fromUtf8(reply->readAll()));
            ui->textEdit->append(errorMsg);
        }
    });

    // 6. 设置超时处理（30秒超时）
    QTimer::singleShot(30000, [this, manager]() {
        manager->disconnect();
        manager->deleteLater();
        ui->textEdit->append("请求超时：30秒内未收到响应");
    });
}
