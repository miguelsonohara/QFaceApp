#include "loginWidget.h"

#include <rknn_face/database.h>

#include <QIcon>
#include <QMouseEvent>
#include <QTimer>

#include "module/keyboard/qtkeyboard.h"

LoginWidget::LoginWidget(int screenWidth, int screenHeight, QWidget *parent) : QWidget(parent),
                                                                               keyBoard(nullptr),
                                                                               _username("admin"),
                                                                               _password("admin"),
                                                                               screenWidth(screenWidth),
                                                                               screenHeight(screenHeight) {
    initUI();
    getData();
    errorTimeout = new QTimer(this);
    errorTimeout->setSingleShot(true);
    connect(errorTimeout, &QTimer::timeout, this, &LoginWidget::onAutoHideTimeout);
}

LoginWidget::~LoginWidget() {
}

void LoginWidget::initUI() {
    QFont font("Ubuntu", 12);
    int editSize = screenWidth / 10;
    int editWidgetWidth = (screenWidth - screenWidth / 7);
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(
        "QWidget {"
        "   background-color: transparent;"
        "}");

    QWidget *container = new QWidget(this);
    container->setStyleSheet(
        "QWidget {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(255, 255, 255, 1),"
        "        stop:1 rgba(255, 248, 248, 1));"
        "    border: 2px solid rgba(230, 200, 200, 1);"
        "    border-radius: 15px;"
        "}");

    titleLabel = new QLabel(tr("Login to setting page"), container);
    titleLabel->setStyleSheet(
        "QLabel {"
        "    color: rgba(253, 37, 37, 1);"
        "    background: transparent;"
        "    font-size: 32px;"
        "    font-weight: bold;"
        "    padding: 10px;"
        "    border: none;"
        "}");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setFixedHeight(editSize * 0.8);

    closeBtn = new QPushButton(container);
    QIcon setIcon;
    setIcon.addFile(":/images/icon_close.png");
    closeBtn->setIcon(setIcon);
    closeBtn->setIconSize(QSize(editSize * 0.6, editSize * 0.6));
    closeBtn->setFixedSize(editSize * 0.7, editSize * 0.7);
    closeBtn->setStyleSheet(
        "QPushButton {"
        "    background: rgb(240, 240, 245);"
        "    border: 1px solid rgb(200, 200, 210);"
        "    border-radius: 8px;"
        "}"
        "QPushButton:hover {"
        "    background: rgb(230, 230, 240);"
        "}");
    connect(closeBtn, &QPushButton::clicked, this, &LoginWidget::onCloseClicked);

    userNameEdit = new QLineEdit(container);
    userNameEdit->setFixedHeight(editSize);
    userNameEdit->setPlaceholderText(tr("Please enter Username"));
    userNameEdit->setFont(font);
    userNameEdit->setMaxLength(12);
    userNameEdit->setStyleSheet(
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
    userNameEdit->installEventFilter(this);

    passwordEdit = new QLineEdit(container);
    passwordEdit->setFixedHeight(editSize);
    passwordEdit->setPlaceholderText(tr("Please enter Password"));
    passwordEdit->setFont(font);
    passwordEdit->setMaxLength(12);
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

    connect(userNameEdit, &QLineEdit::textChanged, this, &LoginWidget::updateLoginButton);
    connect(passwordEdit, &QLineEdit::textChanged, this, &LoginWidget::updateLoginButton);

    errorLabel = new QLabel(container);
    errorLabel->setFixedHeight(editSize * 0.6);
    errorLabel->setStyleSheet(
        "QLabel {"
        "    color: rgba(255, 50, 50, 1);"
        "    background: rgba(255, 240, 240, 1);"
        "    border: 1px solid rgba(255, 200, 200, 1);"
        "    border-radius: 8px;"
        "    padding: 5px 10px;"
        "    font-size: 20px;"
        "    font-weight: bold;"
        "}");
    errorLabel->setAlignment(Qt::AlignCenter);
    errorLabel->setWordWrap(true);
    errorLabel->hide();

    loginBtn = new QPushButton(tr("Login"), container);
    loginBtn->setFixedSize(editWidgetWidth / 3, editSize);
    loginBtn->setStyleSheet(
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
    loginBtn->setEnabled(false);
    connect(loginBtn, &QPushButton::clicked, this, &LoginWidget::onLoginClicked);

    QHBoxLayout *headerLayout = new QHBoxLayout();
    headerLayout->addWidget(titleLabel, 1, Qt::AlignLeft);
    headerLayout->addWidget(closeBtn, 0, Qt::AlignRight);

    QVBoxLayout *containerLayout = new QVBoxLayout(container);
    containerLayout->setContentsMargins(20, 15, 20, 20);
    containerLayout->setSpacing(15);
    containerLayout->addLayout(headerLayout);
    containerLayout->addWidget(userNameEdit);
    containerLayout->addWidget(passwordEdit);
    containerLayout->addWidget(errorLabel);
    containerLayout->addWidget(loginBtn, 0, Qt::AlignHCenter);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(container);

    mainLayout->addWidget(container);

    setLayout(mainLayout);
    setGeometry(screenWidth / 14, screenHeight / 6, editWidgetWidth, screenHeight / 3);
}

void LoginWidget::updateLoginButton() {
    QString username = userNameEdit->text().trimmed();
    QString password = passwordEdit->text().trimmed();

    bool hasUsername = !username.isEmpty();
    bool hasPassword = !password.isEmpty();

    loginBtn->setEnabled(hasUsername && hasPassword);
}

void LoginWidget::onLoginClicked() {
    verifyLogin();
}

void LoginWidget::onCloseClicked() {
    if (errorTimeout->isActive()) {
        errorTimeout->stop();
    }
    errorLabel->hide();
    if (keyBoard) {
        keyBoard->hidePanel();
    }
    emit closeRequested();
}

void LoginWidget::getData() {
    char value[CONFIG_VALUE_LEN];
    if (database_config_get_string(CONFIG_APP_SETTING_USERNAME, value, CONFIG_VALUE_LEN) == 0) {
        _username = QString::fromUtf8(value);
    }
    if (database_config_get_string(CONFIG_APP_SETTING_PASSWORD, value, CONFIG_VALUE_LEN) == 0) {
        _password = QString::fromUtf8(value);
    }
}

void LoginWidget::verifyLogin() {
    QString username = userNameEdit->text().trimmed();
    QString password = passwordEdit->text().trimmed();

    if (username.isEmpty() || password.isEmpty()) {
        showError("Please enter both username and password!");
        return;
    }

    if (username == _username && password == _password) {
        if (errorTimeout->isActive()) {
            errorTimeout->stop();
        }
        errorLabel->hide();
        if (keyBoard) {
            keyBoard->hidePanel();
        }
        emit loginRequested(username, password);
    } else {
        showError("Invalid username or password! Please try again.");
        passwordEdit->clear();
        passwordEdit->setFocus();
    }
}

void LoginWidget::showError(const QString &message) {
    errorLabel->setText(message);
    errorLabel->show();
    errorTimeout->start(5000);
}

void LoginWidget::onAutoHideTimeout() {
    errorLabel->hide();
}

bool LoginWidget::eventFilter(QObject *obj, QEvent *e) {
    if ((obj == userNameEdit || obj == passwordEdit) && e->type() == QEvent::MouseButtonPress) {
        if (errorTimeout->isActive()) {
            errorTimeout->stop();
        }
        errorLabel->hide();
        if (keyBoard && keyBoard->isHidden()) {
            keyBoard->showPanel();
        }
        if (keyBoard) {
            keyBoard->focusLineEdit(static_cast<QLineEdit *>(obj));
        }
    }
    return QWidget::eventFilter(obj, e);
}
