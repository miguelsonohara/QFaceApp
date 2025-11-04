#ifndef DEVICEINFOWIDGET_H
#define DEVICEINFOWIDGET_H

#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWidget>

class DeviceInfoWidget : public QWidget {
    Q_OBJECT

   public:
    explicit DeviceInfoWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~DeviceInfoWidget() override;

   signals:
    void backRequested();

   private slots:
    void onBackClicked();

   private:
    void initUI();
    void createInfoItem(const QString &label, const QString &initialValue, bool isHeader = false);
    void createDeviceInfo();

    int screenWidth;
    int screenHeight;

    QLabel *titleLabel;
    QPushButton *backBtn;
    QVBoxLayout *infoLayout;
    QScrollArea *scrollArea;
    QWidget *scrollContent;

    QMap<QString, QWidget *> infoItems;
    QMap<QString, QLabel *> valueLabels;
};

#endif  // DEVICEINFOWIDGET_H
