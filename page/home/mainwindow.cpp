#include "mainwindow.h"

#include <QGraphicsBlurEffect>
#include <QMouseEvent>

MainWindow *MainWindow::mainWindow = nullptr;

static bool coordIsVaild(int left, int top, int right, int bottom) {
    if (left < 0 || top < 0 || right < 0 || bottom < 0) {
        qDebug("%s: invalid rect(%d, %d, %d, %d)", __func__, left, top, right, bottom);
        return false;
    }

    if (left > right || top > bottom) {
        qDebug("%s: invalid rect(%d, %d, %d, %d)", __func__, left, top, right, bottom);
        return false;
    }

    return true;
}

void MainWindow::camrgb_inc_fps(void) {
    static int frame_count = 0;
    static struct timeval t0;
    struct timeval t1;
    double elapsed_seconds;
    double fps;

    frame_count++;
    gettimeofday(&t1, nullptr);
    elapsed_seconds = (t1.tv_sec - t0.tv_sec) + (t1.tv_usec - t0.tv_usec) / 1000000.0;

    if (elapsed_seconds > 1.0) {
        fps = frame_count / elapsed_seconds;
        qDebug("FPS: %02f", fps);
        frame_count = 0;
        gettimeofday(&t0, nullptr);
    }
}

MainWindow::MainWindow(QWidget *parent)
    : QGraphicsView(parent) {
    mainWindow = this;
    QScreen *primaryScreen = QGuiApplication::primaryScreen();
    desktopRect = primaryScreen->geometry();
    qDebug("DesktopView Rect(%d, %d, %d, %d)", desktopRect.x(), desktopRect.y(),
           desktopRect.width(), desktopRect.height());
    resize(desktopRect.width(), desktopRect.height());
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    videoItem = new VideoItem(desktopRect);
    videoItem->setZValue(0);

    taskBar = new TaskBar(desktopRect.width(), desktopRect.height(), this);

    keyBoard = QKeyBoard::getInstance();

    iniSignalSlots();

    // RGB camera
    setUVCParam(CAMERA_W, CAMERA_H, &w_align, &h_align, &cameraCb);
    faceControlInit(w_align, h_align);
    int ret = uvcCameraInit();
    if (ret < 0) {
        qDebug() << "Init UVC camera RGB failed !!!";
    }

    // IR camera
    setUVCIrParam(CAMERA_W, CAMERA_H, &w_ir_align, &h_ir_align, &cameraIRCb);
    ret = uvcCameraIRInit();
    if (ret < 0) {
        qDebug() << "Init UVC camera IR failed !!!";
    }

    registerPaintBox(&cbBox);
    registerPaintInfo(&idCb);
    registerFaceControl(&controlCb);
    registerPaintFace(&paintFace);

    QGraphicsScene *scene = new QGraphicsScene(this);
    scene->setItemIndexMethod(QGraphicsScene::NoIndex);
    scene->addItem(videoItem);
    QGraphicsProxyWidget *keyBoardProxy = scene->addWidget(keyBoard);
    keyBoardProxy->setZValue(200);
    scene->setSceneRect(scene->itemsBoundingRect());
    setScene(scene);
}

MainWindow::~MainWindow() {
    qDebug() << "Close app";
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    taskBar->mousePressEvent(event);
    QGraphicsView::mousePressEvent(event);
}

void MainWindow::mouseMoveEvent(QMouseEvent *event) {
    taskBar->mouseMoveEvent(event);
    QGraphicsView::mouseMoveEvent(event);
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event) {
    taskBar->mouseReleaseEvent(event);
    QGraphicsView::mouseReleaseEvent(event);
}

void MainWindow::updateScene() {
    scene()->update(0, 0, mainWindow->desktopRect.width(), mainWindow->desktopRect.height());
    update(0, 0, mainWindow->desktopRect.width(), mainWindow->desktopRect.height());
}

void MainWindow::iniSignalSlots() {
    connect(this, &MainWindow::itemDirty, this, &MainWindow::updateScene);
    connect(taskBar, &TaskBar::settingClicked, this, &MainWindow::onSettingsClicked);
}

void MainWindow::cameraCb(void *buf, int size, int w, int h, int id, RgaSURF_FORMAT fmt) {
    Q_UNUSED(size);
    mainWindow->videoItem->render(reinterpret_cast<uchar *>(buf), fmt, 0, w, h);
    emit mainWindow->itemDirty();
    faceConvertDetect(buf, id, fmt);
    faceConvertFeature(buf, id, fmt);
}

void MainWindow::cameraIRCb(void *buf, int size, int w, int h, int id, RgaSURF_FORMAT fmt) {
    Q_UNUSED(size);
    Q_UNUSED(w);
    Q_UNUSED(h);
    faceConvertLiveness(buf, id, fmt);
}

void MainWindow::cbBox(int left, int top, int right, int bottom) {
    int f_l = ((left - 436) < 0) ? 0 : (left - 436);
    int f_r = ((right - 436) < 0) ? 0 : (right - 436);
    int l = f_l * mainWindow->desktopRect.width() / 408;
    int t = top * mainWindow->desktopRect.height() / CAMERA_H;
    int r = f_r * mainWindow->desktopRect.width() / 408;
    int b = bottom * mainWindow->desktopRect.height() / CAMERA_H;
    if (coordIsVaild(l, t, r, b))
        mainWindow->videoItem->setBoxRect(l, t, r, b);
}

void MainWindow::idCb(employee_data data, float score, bool realFace) {
    QString name = QString::fromUtf8(data.name.c_str());
    Q_UNUSED(score);
    struct user_info info;
    if (!realFace) {
        info.state = USER_STATE_FAKE;
    } else {
        if (name == "Unknown") {
            info.state = USER_STATE_REAL_UNREGISTERED;
        } else {
            info.state = USER_STATE_REAL_REGISTERED_WHITE;
        }
    }
    info.data = data;
    memset(info.fullName, 0, NAME_LEN);
    strncpy(info.fullName, data.name.c_str(), data.name.length());
    mainWindow->videoItem->setUserInfo(&info, realFace);
}

void MainWindow::paintFace(void *ptr, int fmt, int width, int height, int x, int y, int w, int h) {
    mainWindow->videoItem->setFaceInfo(ptr, fmt, width, height, x, y, w, h);
}

void MainWindow::controlCb(bool show) {
    mainWindow->videoItem->setBackgroundVisible(show);
    emit mainWindow->itemDirty();
}

bool MainWindow::event(QEvent *event) {
    return QGraphicsView::event(event);
}

void MainWindow::onSettingsClicked() {
    if (videoItem->isVisible()) {
        faceControlPauseResume(true);
        taskBar->enable(false);
        loginWidget = new LoginWidget(desktopRect.width(), desktopRect.height());
        scene()->addWidget(loginWidget);
        loginWidget->setVisible(false);
        connect(loginWidget, &LoginWidget::closeRequested, this, &MainWindow::onCloseSettings);
        connect(loginWidget, &LoginWidget::loginRequested, this, &MainWindow::onLoginRequested);
        if (keyBoard) {
            loginWidget->setKeyboard(keyBoard);
        }
        videoItem->setVisible(false);
        loginWidget->setVisible(true);
    }
    taskBar->hideTaskBar();
}

void MainWindow::onCloseSettings() {
    if (loginWidget) {
        loginWidget->deleteLater();
        loginWidget = nullptr;
    }
    if (settingsWidget) {
        settingsWidget->deleteLater();
        settingsWidget = nullptr;
    }
    taskBar->enable(true);
    videoItem->setVisible(true);
    faceControlPauseResume(false);
}

void MainWindow::onLoginRequested(const QString &username, const QString &password) {
    Q_UNUSED(username);
    Q_UNUSED(password);

    settingsWidget = new SettingsWidget(desktopRect.width(), desktopRect.height());
    scene()->addWidget(settingsWidget);
    settingsWidget->setVisible(false);
    connect(settingsWidget, &SettingsWidget::backRequested, this, &MainWindow::onCloseSettings);
    connect(settingsWidget, &SettingsWidget::handleItemRequested, this, &MainWindow::onHandleSettingsItem);
    if (loginWidget) {
        loginWidget->deleteLater();
        loginWidget = nullptr;
    }
    settingsWidget->setVisible(true);
}

void MainWindow::onHandleSettingsItem(const QString &itemTitle) {
    if (itemTitle == "Device info") {
        if (!deviceInfo) {
            deviceInfo = new DeviceInfoWidget(desktopRect.width(), desktopRect.height());
            scene()->addWidget(deviceInfo);
            deviceInfo->setVisible(false);
            connect(deviceInfo, &DeviceInfoWidget::backRequested, this, &MainWindow::onSettingResume);
        }
        settingsWidget->setVisible(false);
        deviceInfo->setVisible(true);
    } else if (itemTitle == "WLan") {
        if (!wlanWidget) {
            wlanWidget = new WLANWidget(desktopRect.width(), desktopRect.height());
            wlanWidgetProxy = scene()->addWidget(wlanWidget);
            wlanWidget->setVisible(false);
            connect(wlanWidget, &WLANWidget::backRequested, this, &MainWindow::onSettingResume);
            connect(wlanWidget, &WLANWidget::handleItemRequested, this, &MainWindow::onHandleWifiItem);
        }
        settingsWidget->setVisible(false);
        wlanWidget->setVisible(true);
    } else if (itemTitle == "Display") {
        if (!displayWidget) {
            displayWidget = new DisplayWidget(desktopRect.width(), desktopRect.height());
            scene()->addWidget(displayWidget);
            displayWidget->setVisible(false);
            connect(displayWidget, &DisplayWidget::backRequested, this, &MainWindow::onSettingResume);
            connect(displayWidget, &DisplayWidget::changeSettingRequested, this, &MainWindow::onChangeSetting);
        }
        settingsWidget->setVisible(false);
        displayWidget->setVisible(true);
    } else if (itemTitle == "Sound") {
        if (!soundWidget) {
            soundWidget = new SoundWidget(desktopRect.width(), desktopRect.height());
            scene()->addWidget(soundWidget);
            soundWidget->setVisible(false);
            connect(soundWidget, &SoundWidget::backRequested, this, &MainWindow::onSettingResume);
        }
        settingsWidget->setVisible(false);
        soundWidget->setVisible(true);
    } else if (itemTitle == "Odoo Server") {
        if (!odooServerWidget) {
            odooServerWidget = new OdooServerWidget(desktopRect.width(), desktopRect.height());
            scene()->addWidget(odooServerWidget);
            odooServerWidget->setVisible(false);
            connect(odooServerWidget, &OdooServerWidget::backRequested, this, &MainWindow::onSettingResume);
            if (keyBoard) {
                odooServerWidget->setKeyboard(keyBoard);
            }
        }
        settingsWidget->setVisible(false);
        odooServerWidget->setVisible(true);
    } else if (itemTitle == "DBoard Server") {
        if (!dboardServerWidget) {
            dboardServerWidget = new DBoardServerWidget(desktopRect.width(), desktopRect.height());
            scene()->addWidget(dboardServerWidget);
            dboardServerWidget->setVisible(false);
            connect(dboardServerWidget, &DBoardServerWidget::backRequested, this, &MainWindow::onSettingResume);
            if (keyBoard) {
                dboardServerWidget->setKeyboard(keyBoard);
            }
        }
        settingsWidget->setVisible(false);
        dboardServerWidget->setVisible(true);
    } else if (itemTitle == "Security") {
        if (!securityWidget) {
            securityWidget = new SecurityWidget(desktopRect.width(), desktopRect.height());
            scene()->addWidget(securityWidget);
            securityWidget->setVisible(false);
            connect(securityWidget, &SecurityWidget::backRequested, this, &MainWindow::onSettingResume);
            if (keyBoard) {
                securityWidget->setKeyboard(keyBoard);
            }
        }
        settingsWidget->setVisible(false);
        securityWidget->setVisible(true);
    } else if (itemTitle == "User Management") {
        if (!userManagementWidget) {
            userManagementWidget = new UserManagementWidget(desktopRect.width(), desktopRect.height());
            scene()->addWidget(userManagementWidget);
            userManagementWidget->setVisible(false);
            connect(userManagementWidget, &UserManagementWidget::backRequested, this, &MainWindow::onSettingResume);
            if (keyBoard) {
                userManagementWidget->setKeyboard(keyBoard);
            }
        }
        settingsWidget->setVisible(false);
        userManagementWidget->setVisible(true);
    } else if (itemTitle == "Log") {
        qDebug() << "Opening Log viewer...";
    } else {
        qDebug() << "Opening" << itemTitle << "settings...";
    }
}

void MainWindow::onSettingResume() {
    if (deviceInfo) {
        deviceInfo->deleteLater();
        deviceInfo = nullptr;
    }
    if (wlanWidget) {
        wlanWidget->deleteLater();
        wlanWidget = nullptr;
    }
    if (displayWidget) {
        displayWidget->deleteLater();
        displayWidget = nullptr;
    }
    if (soundWidget) {
        soundWidget->deleteLater();
        soundWidget = nullptr;
    }
    if (odooServerWidget) {
        odooServerWidget->deleteLater();
        odooServerWidget = nullptr;
    }
    if (dboardServerWidget) {
        dboardServerWidget->deleteLater();
        dboardServerWidget = nullptr;
    }
    if (securityWidget) {
        securityWidget->deleteLater();
        securityWidget = nullptr;
    }
    if (userManagementWidget) {
        userManagementWidget->deleteLater();
        userManagementWidget = nullptr;
    }
    settingsWidget->setVisible(true);
}

void MainWindow::onChangeSetting() {
    setConfigs();
}

void MainWindow::onHandleWifiItem(const QString &ssid) {
    passwordDialog = new WLANPasswordDialog(desktopRect.width(), desktopRect.height(), ssid);
    QGraphicsProxyWidget *passwordDialogProxy = scene()->addWidget(passwordDialog);
    passwordDialogProxy->setZValue(4);
    passwordDialog->setVisible(false);
    if (keyBoard) {
        passwordDialog->setKeyboard(keyBoard);
    }

    if (wlanWidgetProxy) {
        QGraphicsBlurEffect *blurEffect = new QGraphicsBlurEffect;
        blurEffect->setBlurRadius(10);
        wlanWidgetProxy->setGraphicsEffect(blurEffect);
        wlanWidget->setEnabled(false);
    }

    connect(passwordDialog, &WLANPasswordDialog::connectRequested, this, &MainWindow::onWifiConnectRequested);

    passwordDialog->exec();
    if (wlanWidgetProxy) {
        wlanWidgetProxy->setGraphicsEffect(nullptr);
        wlanWidget->setEnabled(true);
    }

    passwordDialog->deleteLater();
}

void MainWindow::onWifiConnectRequested(const QString &ssid, const QString &password) {
    if (wlanWidget) {
        wlanWidget->connectWifi(ssid, password);
    }
}
