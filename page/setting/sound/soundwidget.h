#ifndef SOUNDWIDGET_H
#define SOUNDWIDGET_H

#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>
#include <QWidget>

class SoundWidget : public QWidget {
    Q_OBJECT

   public:
    explicit SoundWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~SoundWidget() override;

   signals:
    void backRequested();

   protected:
    void mousePressEvent(QMouseEvent *event);

   private slots:
    void onBackClicked();
    void onVolumeSliderReleased();

   private:
    void initUI();
    void createSoundSection();
    void setVolumeSlider();

    int screenWidth;
    int screenHeight;

    QLabel *titleLabel;
    QPushButton *backBtn;
    QVBoxLayout *mainLayout;
    QSlider *volumeSlider;
};

#endif  // SOUNDWIDGET_H
