#ifndef WLANWIDGET_H
#define WLANWIDGET_H

#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWidget>

#include "module/switch/switch.h"

class WLANWidget : public QWidget {
    Q_OBJECT

   public:
    explicit WLANWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~WLANWidget() override;

    void connectWifi(const QString &ssid, const QString &password);

   signals:
    void backRequested();
    void handleItemRequested(const QString &ssid);

   protected:
    // bool eventFilter(QObject *obj, QEvent *e);
    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);

   private slots:
    void onBackClicked();
    void onToggleClicked(bool checked);
    void onRefreshClicked();
    void checkConnectionStatus();

   private:
    void initUI();
    void createWLANSection();
    void setConnectedWifi(const QString &ssid, const QString &frequency, int signalStrength = 0);
    QWidget *createWLANItem(const QString &ssid, const QString &frequency, int signalStrength, bool isConnected = false);
    QString getIconWifiSignal(int rssi);
    QWidget *findItemWidget(QWidget *child);
    void updateConnectedWifiDisplay();
    void updateCurrentNetwork();
    void clearAvailableNetworks();
    void startScan(int delay = 1000);

    int screenWidth;
    int screenHeight;

    QLabel *titleLabel;
    QPushButton *backBtn;
    QPushButton *refreshBtn;
    QVBoxLayout *mainLayout;
    QScrollArea *scrollArea;
    QWidget *scrollContent;
    QLabel *scanning;
    QPoint mousePoint;

    // Connected wifi info
    QString connectedSSID;
    QString connectedFrequency;
    int connectedSignalStrength;
    QWidget *connectedWidget;
    QWidget *availableNetworksContainer;

    QMap<QString, QWidget *> wlanItems;
    Switch *wlanToggleBtn;

    // Connection check
    QTimer *connectionTimer;
    int connectionTimeout;
};

#endif  // WLANWIDGET_H
