#ifndef TASKBAR_H
#define TASKBAR_H

#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QTimer>
#include <QWidget>

class TaskBar : public QWidget {
    Q_OBJECT

   public:
    explicit TaskBar(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~TaskBar() override;

    void showTaskBar();
    void hideTaskBar();
    bool isVisible() const { return taskBarVisible; }
    void enable(bool enable);
    void mousePressEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);

   signals:
    void settingClicked();

   private slots:
    void onAutoHideTimeout();

   private:
    void initUI();

    QPushButton *taskBarSettingBtn;
    QPropertyAnimation *taskBarAnimation;
    QTimer *autoHideTimer;
    bool taskBarVisible;
    bool isSwiping;
    bool taskBarEnable;
    QPoint swipeStartPos;
    int taskBarHeight;
    int screenWidth;
};

#endif  // TASKBAR_H
