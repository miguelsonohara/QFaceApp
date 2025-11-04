#include "taskbar.h"

TaskBar::TaskBar(int screenWidth, int screenHeight, QWidget *parent)
    : QWidget(parent), taskBarVisible(false), isSwiping(false), taskBarEnable(true), screenWidth(screenWidth) {
    taskBarHeight = screenHeight / 12;
    initUI();
}

TaskBar::~TaskBar() {
    if (autoHideTimer->isActive()) {
        autoHideTimer->stop();
    }
}

void TaskBar::initUI() {
    setGeometry(0, -taskBarHeight, screenWidth, taskBarHeight);
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: rgba(0, 0, 0, 180);");
    int btnSize = taskBarHeight * 0.6;
    taskBarSettingBtn = new QPushButton(this);
    taskBarSettingBtn->setGeometry(screenWidth - btnSize - 10,
                                   (taskBarHeight - btnSize) / 2,
                                   btnSize, btnSize);
    taskBarSettingBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: transparent;"
        "   border: 2px solid white;"
        "   border-radius: " +
        QString::number(btnSize / 2) +
        "px;"
        "   color: white;"
        "   font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "   background-color: rgba(255, 255, 255, 100);"
        "}");
    taskBarSettingBtn->setText("⚙");

    taskBarAnimation = new QPropertyAnimation(this, "geometry");
    taskBarAnimation->setDuration(300);
    taskBarAnimation->setEasingCurve(QEasingCurve::OutCubic);

    autoHideTimer = new QTimer(this);
    autoHideTimer->setSingleShot(true);
    connect(autoHideTimer, &QTimer::timeout, this, &TaskBar::onAutoHideTimeout);
    connect(taskBarSettingBtn, &QPushButton::clicked, this, &TaskBar::settingClicked);
}

void TaskBar::showTaskBar() {
    if (taskBarVisible)
        return;

    taskBarAnimation->setStartValue(geometry());
    taskBarAnimation->setEndValue(QRect(0, 0, screenWidth, taskBarHeight));
    taskBarAnimation->start();

    taskBarVisible = true;
    raise();
    autoHideTimer->start(3000);
}

void TaskBar::enable(bool enable) {
    taskBarEnable = enable;
}

void TaskBar::hideTaskBar() {
    if (!taskBarVisible)
        return;

    if (autoHideTimer->isActive()) {
        autoHideTimer->stop();
    }
    taskBarAnimation->setStartValue(geometry());
    taskBarAnimation->setEndValue(QRect(0, -taskBarHeight, screenWidth, taskBarHeight));
    taskBarAnimation->start();

    taskBarVisible = false;
}

void TaskBar::onAutoHideTimeout() {
    hideTaskBar();
}

void TaskBar::mousePressEvent(QMouseEvent *event) {
    if (!taskBarEnable) {
        return;
    }

    if (!taskBarVisible && event->pos().y() <= 50) {
        isSwiping = true;
        swipeStartPos = event->pos();

        setGeometry(0, -taskBarHeight, screenWidth, taskBarHeight);
        show();
        raise();
        if (autoHideTimer->isActive()) {
            autoHideTimer->stop();
        }
    } else if (taskBarVisible && event->pos().y() > taskBarHeight) {
        hideTaskBar();
    }
}

void TaskBar::mouseMoveEvent(QMouseEvent *event) {
    if (!taskBarEnable) {
        return;
    }

    if (isSwiping) {
        int deltaY = event->pos().y() - swipeStartPos.y();
        if (deltaY > 0 && !taskBarVisible) {
            int newY = qMin(0, -taskBarHeight + deltaY);
            setGeometry(0, newY, screenWidth, taskBarHeight);
        }
    }
}

void TaskBar::mouseReleaseEvent(QMouseEvent *event) {
    if (!taskBarEnable) {
        return;
    }

    if (isSwiping && event->button() == Qt::LeftButton) {
        isSwiping = false;
        int deltaY = event->pos().y() - swipeStartPos.y();

        if (deltaY > taskBarHeight / 3) {
            setGeometry(0, 0, screenWidth, taskBarHeight);
            taskBarVisible = true;
            autoHideTimer->start(3000);
        } else {
            setGeometry(0, -taskBarHeight, screenWidth, taskBarHeight);
            taskBarVisible = false;
        }
    }
}
