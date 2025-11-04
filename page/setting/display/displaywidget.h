#ifndef DISPLAYWIDGET_H
#define DISPLAYWIDGET_H

#include <QButtonGroup>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>
#include <QWidget>

#include "module/switch/switch.h"

class DisplayWidget : public QWidget {
    Q_OBJECT

   public:
    explicit DisplayWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~DisplayWidget() override;

   signals:
    void backRequested();
    void changeSettingRequested();

   protected:
    void mousePressEvent(QMouseEvent *event);

   private slots:
    void onBackClicked();
    void onBrightnessChanged(int value);
    void onFlashModeChanged(QAbstractButton *button);

   private:
    void initUI();
    void createDisplaySection();
    void setBrightnessSliderRange();
    void setBrightnessSlider();
    void setFlashLedCheckBox();

    int screenWidth;
    int screenHeight;

    QLabel *titleLabel;
    QPushButton *backBtn;
    QVBoxLayout *mainLayout;
    QSlider *brightnessSlider;

    QCheckBox *autoFlashCheckBox;
    QCheckBox *flashOnCheckBox;
    QCheckBox *flashOffCheckBox;
    QButtonGroup *flashModeGroup;
};

#endif  // DISPLAYWIDGET_H
