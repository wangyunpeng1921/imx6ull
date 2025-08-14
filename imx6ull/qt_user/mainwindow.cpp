#include "mainwindow.h"
#include "ui_mainwindow.h"


MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
//构造函数主体
{
    ui->setupUi(this);
    m_adc_handle = new adc_handle();
    m_weather    = new Weather_ui();
    m_key_input  = new Key_input();
    m_map_get_ui  = new Map_ui();
    m_photo_view_ui = new Photo_view();
    m_video_player_ui = new Video_Player();
    m_video_view_ui = new Video_view();
    // 初始隐藏副界面
    //m_adc_handle->hide();

    // 连接信号槽

    // 副界面请求返回主界面
    connect(m_adc_handle, &adc_handle::returnToMain, this, &MainWindow::handleReturnFrom_adc_handle);

    connect(m_weather,&Weather_ui::returnToMain,this,&MainWindow::handleReturnFrom_weather);

    connect(m_key_input,&Key_input::returnToMain,this,&MainWindow::handleReturnFrom_key_input);

    connect(m_map_get_ui,&Map_ui::returnToMain,this,&MainWindow::handleReturnFrom_location_get);

    connect(m_photo_view_ui,&Photo_view::returnToMain,this,&MainWindow::handleReturnFrom_photo_view);

    connect(m_video_player_ui,&Video_Player::returnToMain,this,&MainWindow::handleReturnFrom_video_player_ui);

    connect(m_video_view_ui,&Video_view::returnToMain,this,&MainWindow::handleReturnFrom_video_view_ui);

    screen_shot_init();    //截屏功能初始化




}

MainWindow::~MainWindow()
{
    delete ui;
    delete m_adc_handle;
}
// adc_handle_key
void MainWindow::on_switch_adc_handle_clicked()
{
    this->hide();
    this->m_adc_handle->show();
}

// 处理从adc_handle返回
void MainWindow::handleReturnFrom_adc_handle()
{
    this->show();  // 显示主界面
}

// weather key
void MainWindow::on_Weather_clicked()
{
    this->hide();
    this->m_weather->show();
}
void MainWindow::handleReturnFrom_weather()
{
    this->show();  // 显示主界面

}

void MainWindow::on_key_input_button_clicked()
{
    this->hide();
    this->m_key_input->show();
}
void MainWindow::handleReturnFrom_key_input()
{
    this->show();  // 显示主界面
}


void MainWindow::on_Get_location_Button_clicked()
{
    this->hide();
    this->m_map_get_ui->show();
}

void MainWindow::handleReturnFrom_location_get()
{
    this->show();  // 显示主界面

}

void MainWindow::screen_shot_init() {
    // 创建监听线程
    QThread *thread = new QThread;
    KeyListener *listener = new KeyListener;
    listener->moveToThread(thread);
    ui->textEdit->append("创建监听线程");

    // 连接信号槽
    connect(thread, &QThread::started, listener, &KeyListener::startListening);
    connect(listener, &KeyListener::keyPressed, this, [this](int code) {
        ui->textEdit->append("按键按下，触发截图");
        if (code == 3) {
            // 使用原生文件操作读取FB
            int fb_fd = open("/dev/fb0", O_RDONLY);
            if (fb_fd < 0) {
                ui->textEdit->append("无法打开/dev/fb0");
                return;
            }

            // 直接映射帧缓冲区
            unsigned char *fb_mem = (unsigned char *)mmap(NULL, 1024 * 600 * 4, PROT_READ, MAP_SHARED, fb_fd, 0);
            if (fb_mem == MAP_FAILED) {
                ui->textEdit->append("内存映射失败");
                ::close(fb_fd);
                return;
            }

            // 创建QImage并转换像素格式
            QImage image(1024, 600, QImage::Format_ARGB32);
            for (int y = 0; y < 600; y++) {
                for (int x = 0; x < 1024; x++) {
                    uint32_t pixel = *((uint32_t*)(fb_mem + (y*1024 + x)*4));
                    int r = (pixel >> 16) & 0xFF;
                    int g = (pixel >> 8) & 0xFF;
                    int b = pixel & 0xFF;
                    image.setPixel(x, y, qRgb(r, g, b));
                }
            }

            // 保存截图并释放资源
            QDateTime CurrentDatetime = QDateTime::currentDateTime();
            QString timestamp = CurrentDatetime.toString("yyyy_MM_dd_hh_mm_ss"); // 格式化为: 20240630_153025
            QString filepath = QString("/mnt/screen_Shot_photo/screenshot_%1.png").arg(timestamp);
            image.save(filepath);
            ui->textEdit->append(QString("保存截图到:%1").arg(filepath));
            munmap(fb_mem, 1024 * 600 * 4);
            ::close(fb_fd);
        }
    });

    thread->start();
}


void MainWindow::on_Get_Screen_shot_Button_clicked()
{
    this->hide();

    // 使用QPointer自动管理内存更安全
    if(m_photo_view_ui==nullptr)  // 如果使用QPointer
    {
        m_photo_view_ui = new Photo_view();
        connect(m_photo_view_ui, &Photo_view::returnToMain,
                this, &MainWindow::handleReturnFrom_photo_view);
    }
    m_photo_view_ui->show();
}

void MainWindow::handleReturnFrom_photo_view()
{
    // 安全删除方案
        if(m_photo_view_ui)
        {
            m_photo_view_ui->hide();  // 先隐藏
            m_photo_view_ui->deleteLater();  // 延迟删除
            m_photo_view_ui = nullptr;  // 置空指针
        }
        this->show();
}

void MainWindow::on_Get_camera_Button_clicked()
{
    this->hide();

    // 使用QPointer自动管理内存更安全
    if(m_camera_ui==nullptr)  // 如果使用QPointer
    {
        m_camera_ui = new Camera_ui();
        connect(m_camera_ui, &Camera_ui::returnToMain,
                this, &MainWindow::handleReturnFrom_camera_ui);
        connect(m_camera_ui, &Camera_ui::view_photo_from_Camera,
                this, &MainWindow::handleReturnFrom_camera_ui_to_view_photo);
    }
    m_camera_ui->show();
}

void MainWindow::handleReturnFrom_camera_ui()
{
    // 安全删除方案
        if(m_camera_ui)
        {
            m_camera_ui->hide();  // 先隐藏
            m_camera_ui->deleteLater();  // 延迟删除
            m_camera_ui = nullptr;  // 置空指针
        }
        this->show();
}


void MainWindow::handleReturnFrom_camera_ui_to_view_photo()
{
    this->hide();

    // 使用QPointer自动管理内存更安全
    if(m_photo_view_ui==nullptr)  // 如果使用QPointer
    {
        m_photo_view_ui = new Photo_view();
        connect(m_photo_view_ui, &Photo_view::returnToMain,
                this, &MainWindow::handleReturnFrom_photo_view);
    }

    if(m_camera_ui)
    {
        m_camera_ui->hide();  // 先隐藏
        m_camera_ui->deleteLater();  // 延迟删除
        m_camera_ui = nullptr;  // 置空指针
    }
    m_photo_view_ui->show();
}

void MainWindow::on_Go_to_opencv_Button_clicked()
{
    this->hide();

    // 使用QPointer自动管理内存更安全
    if(m_opencv_ui==nullptr)  // 如果使用QPointer
    {
        m_opencv_ui = new opencv_ui();
        connect(m_opencv_ui, &opencv_ui::returnToMain,
                this, &MainWindow::handleReturnFrom_opencv_ui);
    }
    m_opencv_ui->show();
}

void MainWindow::handleReturnFrom_opencv_ui()
{
    // 安全删除方案
        if(m_opencv_ui)
        {
            m_opencv_ui->hide();  // 先隐藏
            m_opencv_ui->deleteLater();  // 延迟删除
            m_opencv_ui = nullptr;  // 置空指针
        }
        this->show();

}

void MainWindow::on_Video_player_Button_clicked()
{
    this->hide();

    // 使用QPointer自动管理内存更安全
    if(m_video_player_ui==nullptr)  // 如果使用QPointer
    {
        m_video_player_ui = new Video_Player();
        connect(m_video_player_ui, &Video_Player::returnToMain,
                this, &MainWindow::handleReturnFrom_video_player_ui);
    }
    m_video_player_ui->show();
}


void MainWindow::handleReturnFrom_video_player_ui()
{
    // 安全删除方案
        if(m_video_player_ui)
        {
            m_video_player_ui->hide();  // 先隐藏
            m_video_player_ui->deleteLater();  // 延迟删除
            m_video_player_ui = nullptr;  // 置空指针
        }
        this->show();
}

void MainWindow::on_Video_view_Button_clicked()
{
    this->hide();

    // 使用QPointer自动管理内存更安全
    if(m_video_view_ui==nullptr)  // 如果使用QPointer
    {
        m_video_view_ui = new Video_view();
        connect(m_video_view_ui, &Video_view::returnToMain,
                this, &MainWindow::handleReturnFrom_video_view_ui);
    }
    m_video_view_ui->show();
}

void MainWindow::handleReturnFrom_video_view_ui()
{
    // 安全删除方案
        if(m_video_view_ui)
        {
            m_video_view_ui->hide();  // 先隐藏
            m_video_view_ui->deleteLater();  // 延迟删除
            m_video_view_ui = nullptr;  // 置空指针
        }
        this->show();
}
