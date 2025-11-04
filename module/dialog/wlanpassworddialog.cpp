#include "wlanpassworddialog.h"

#include <QDebug>
#include <QIcon>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>

WLANPasswordDialog::WLANPasswordDialog(int screenWidth, int screenHeight, const QString &ssid, QWidget *parent)
    : QDialog(parent), keyBoard(nullptr), screenWidth(screenWidth), screenHeight(screenHeight), ssid(ssid) {
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setModal(true);

    initUI();
}

WLANPasswordDialog::~WLANPasswordDialog() {
}

void WLANPasswordDialog::initUI() {
    QFont font("Ubuntu", 12);
    int editSize = screenWidth / 10;
    int dialogWidth = (screenWidth - screenWidth / 7);
    int dialogHeight = screenHeight / 3;

    setFixedSize(screenWidth, screenHeight);

    QWidget *container = new QWidget(this);
    container->setStyleSheet(
        "QWidget {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(255, 255, 255, 1),"
        "        stop:1 rgba(255, 248, 248, 1));"
        "    border: 2px solid rgba(230, 200, 200, 1);"
        "    border-radius: 15px;"
        "}");
    container->setFixedSize(dialogWidth, dialogHeight);
    container->move((screenWidth - dialogWidth) / 2, (screenHeight - dialogHeight) / 3);

    ssidLabel = new QLabel(ssid, container);
    ssidLabel->setStyleSheet(
        "QLabel {"
        "    color: rgba(0, 0, 0, 1);"
        "    background: transparent;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    padding: 5px;"
        "    border: none;"
        "}");
    ssidLabel->setAlignment(Qt::AlignCenter);
    ssidLabel->setFixedHeight(editSize * 0.6);

    passwordEdit = new QLineEdit(container);
    passwordEdit->setFixedHeight(editSize);
    passwordEdit->setPlaceholderText(tr("Enter WiFi password"));
    passwordEdit->setFont(font);
    passwordEdit->setMaxLength(64);
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setStyleSheet(
        "QLineEdit {"
        "    background: white;"
        "    border: 2px solid rgba(230, 220, 220, 1);"
        "    border-radius: 10px;"
        "    padding: 0px 10px;"
        "    color: rgb(60, 60, 70);"
        "    font-size: 28px;"
        "}"
        "QLineEdit:focus {"
        "    border: 2px solid rgba(255, 100, 100, 1);"
        "}");
    passwordEdit->installEventFilter(this);

    connect(passwordEdit, &QLineEdit::textChanged, this, &WLANPasswordDialog::updateConnectButton);

    // Button container
    QWidget *buttonWidget = new QWidget(container);
    buttonWidget->setStyleSheet(
        "QWidget {"
        "    background-color: transparent;"
        "    border: none;"
        "}");
    buttonWidget->setFixedHeight(editSize);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    buttonLayout->setSpacing(100);

    cancelBtn = new QPushButton(tr("Cancel"), buttonWidget);
    cancelBtn->setFixedSize(dialogWidth / 3, editSize);
    cancelBtn->setStyleSheet(
        "QPushButton {"
        "    background: rgba(150, 150, 150, 1);"
        "    color: white;"
        "    border: none;"
        "    border-radius: 10px;"
        "    font-weight: bold;"
        "    font-size: 28px;"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(120, 120, 120, 1);"
        "}");
    connect(cancelBtn, &QPushButton::clicked, this, &WLANPasswordDialog::onCancelClicked);

    connectBtn = new QPushButton(tr("Connect"), buttonWidget);
    connectBtn->setFixedSize(dialogWidth / 3, editSize);
    connectBtn->setStyleSheet(
        "QPushButton {"
        "    background: rgba(253, 37, 37, 1);"
        "    color: white;"
        "    border: none;"
        "    border-radius: 10px;"
        "    font-weight: bold;"
        "    font-size: 28px;"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(211, 38, 38, 1);"
        "}"
        "QPushButton:disabled {"
        "    background: rgba(211, 38, 38, 0.2);"
        "    color: rgba(255, 255, 255, 1);"
        "}");
    connectBtn->setEnabled(false);
    connect(connectBtn, &QPushButton::clicked, this, &WLANPasswordDialog::onConnectClicked);

    buttonLayout->addWidget(cancelBtn);
    buttonLayout->addWidget(connectBtn);

    QVBoxLayout *containerLayout = new QVBoxLayout(container);
    containerLayout->setContentsMargins(20, 15, 20, 20);
    containerLayout->setSpacing(15);
    containerLayout->addWidget(ssidLabel);
    containerLayout->addWidget(passwordEdit);
    containerLayout->addWidget(buttonWidget, 0, Qt::AlignHCenter);

    passwordEdit->setFocus();
    QTimer::singleShot(100, this, [this]() {
        if (keyBoard) {
            keyBoard->showPanel();
            keyBoard->focusLineEdit(passwordEdit);
        }
    });
}

void WLANPasswordDialog::updateConnectButton() {
    QString password = passwordEdit->text().trimmed();
    connectBtn->setEnabled((!password.isEmpty() && password.length() >= 8));
}

void WLANPasswordDialog::onConnectClicked() {
    QString password = passwordEdit->text().trimmed();

    if (password.isEmpty()) {
        return;
    }
    if (keyBoard) {
        keyBoard->hidePanel();
    }
    emit connectRequested(ssid, password);
    accept();
}

void WLANPasswordDialog::onCancelClicked() {
    if (keyBoard) {
        keyBoard->hidePanel();
    }
    reject();
}

bool WLANPasswordDialog::eventFilter(QObject *obj, QEvent *e) {
    if (obj == passwordEdit && e->type() == QEvent::MouseButtonPress) {
        if (keyBoard && keyBoard->isHidden()) {
            keyBoard->showPanel();
        }
        if (keyBoard) {
            keyBoard->focusLineEdit(static_cast<QLineEdit *>(obj));
        }
        return true;
    }
    return QDialog::eventFilter(obj, e);
}

void WLANPasswordDialog::hideEvent(QHideEvent *event) {
    Q_UNUSED(event)
    passwordEdit->clear();
}

void WLANPasswordDialog::paintEvent(QPaintEvent *event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QColor backgroundColor(0, 0, 0, 128);
    painter.fillRect(rect(), backgroundColor);

    QDialog::paintEvent(event);
}
