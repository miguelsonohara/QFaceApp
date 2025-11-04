#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <rknn_face/include/face_control.h>

#include <QDebug>
#include <QGraphicsView>
#include <QtWidgets/QtWidgets>

#include "module/dialog/wlanpassworddialog.h"
#include "module/drm/videoitem.h"
#include "module/keyboard/qtkeyboard.h"
#include "page/login/loginWidget.h"
#include "page/setting/dboardserver/dboardserverwidget.h"
#include "page/setting/deviceinfo/deviceinfowidget.h"
#include "page/setting/display/displaywidget.h"
#include "page/setting/odooserver/odooserverwidget.h"
#include "page/setting/security/securitywidget.h"
#include "page/setting/settingswidget.h"
#include "page/setting/sound/soundwidget.h"
#include "page/setting/usermanagement/usermanagementwidget.h"
#include "page/setting/wlan/wlanwidget.h"
#include "page/taskBar/taskbar.h"

#define CAMERA_W 1280
#define CAMERA_H 720

class MainWindow : public QGraphicsView {
    Q_OBJECT

   public:
    static MainWindow *mainWindow;
    explicit MainWindow(QWidget *parent = nullptr);
    virtual ~MainWindow() override;

   protected:
    bool event(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

   private:
    QRect desktopRect;
    VideoItem *videoItem;
    QKeyBoard *keyBoard;

    QGraphicsProxyWidget *wlanWidgetProxy = nullptr;

    // Separate components
    TaskBar *taskBar;
    LoginWidget *loginWidget;
    SettingsWidget *settingsWidget;

    int w_align;
    int h_align;
    int w_ir_align;
    int h_ir_align;

    // pages
    DeviceInfoWidget *deviceInfo = nullptr;
    WLANWidget *wlanWidget = nullptr;
    WLANPasswordDialog *passwordDialog = nullptr;
    DisplayWidget *displayWidget = nullptr;
    SoundWidget *soundWidget = nullptr;
    OdooServerWidget *odooServerWidget = nullptr;
    DBoardServerWidget *dboardServerWidget = nullptr;
    SecurityWidget *securityWidget = nullptr;
    UserManagementWidget *userManagementWidget = nullptr;

    void iniSignalSlots();
    static void camrgb_inc_fps();
    static void cameraCb(void *buf, int size, int w, int h, int id, RgaSURF_FORMAT fmt);
    static void cameraIRCb(void *buf, int size, int w, int h, int id, RgaSURF_FORMAT fmt);
    static void cbBox(int left, int top, int right, int bottom);
    static void idCb(employee_data data, float score, bool realFace);
    static void paintFace(void *ptr, int fmt, int width, int height, int x, int y, int w, int h);
    static void controlCb(bool show);

   signals:
    void itemDirty();

   private slots:
    void updateScene();
    // Login screen
    void onLoginRequested(const QString &username, const QString &password);
    // Settings screen
    void onSettingsClicked();
    void onCloseSettings();
    void onHandleSettingsItem(const QString &itemTitle);
    void onHandleWifiItem(const QString &ssid);
    void onWifiConnectRequested(const QString &ssid, const QString &password);
    void onSettingResume();
    void onChangeSetting();
};

#endif  // MAINWINDOW_H
