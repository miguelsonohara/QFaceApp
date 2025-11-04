#ifndef SETTINGSWIDGET_H
#define SETTINGSWIDGET_H

#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWidget>

// #include "deviceinfo/deviceinfowidget.h"
// #include "wlan/wlanwidget.h"

class SettingsWidget : public QWidget {
    Q_OBJECT

   public:
    explicit SettingsWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~SettingsWidget() override;

   signals:
    void backRequested();
    void handleItemRequested(const QString &itemTitle);

   private slots:
    void onBackClicked();
    // void onResume();

   protected:
    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);

   private:
    void initUI();
    void createSettingItem(const QString &iconPath, const QString &title);
    void onItemClicked(const QString &itemTitle);
    QString getItemTitleFromWidget(QWidget *widget);
    QWidget *findItemWidget(QWidget *child);

    int screenWidth;
    int screenHeight;

    QLabel *titleLabel;
    QPushButton *backBtn;
    QVBoxLayout *settingsLayout;
    QScrollArea *scrollArea;
    QWidget *scrollContent;
    QPoint mousePoint;

    QMap<QString, QWidget *> settingItems;
    QString selectedItem;

    // // pages
    // DeviceInfoWidget *deviceInfo = nullptr;
    // WLANWidget *wlanWidget = nullptr;
};

#endif  // SETTINGSWIDGET_H
