#include "securitywidget.h"

#include <rknn_face/database.h>
#include <rknn_face/version.h>

#include <QIcon>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>
#include <QTimer>

#include "module/keyboard/qtkeyboard.h"

SecurityWidget::SecurityWidget(int screenWidth, int screenHeight, QWidget *parent)
    : QWidget(parent),
      keyBoard(nullptr),
      screenWidth(screenWidth),
      screenHeight(screenHeight),
      isDataChanged(false) {
    initUI();
}

SecurityWidget::~SecurityWidget() {
}

void SecurityWidget::initUI() {
    QFont font("Ubuntu", 12);
    int titleHeight = screenWidth / 6;

    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(
        "QWidget {"
        "   background-color: #f5f5f5;"
        "}");

    // Header widget with back button and title
    QWidget *headerWidget = new QWidget(this);
    headerWidget->setFixedHeight(titleHeight);
    headerWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "    border-bottom: 1px solid #e0e0e0;"
        "}");

    // Back button
    backBtn = new QPushButton(headerWidget);
    QIcon backIcon;
    backIcon.addFile(":/images/icon_back.png");
    backBtn->setIcon(backIcon);
    backBtn->setIconSize(QSize(titleHeight * 0.5, titleHeight * 0.5));
    backBtn->setFixedSize(titleHeight * 0.7, titleHeight * 0.7);
    backBtn->setStyleSheet(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(200, 200, 200, 0.3);"
        "    border-radius: 8px;"
        "}");
    connect(backBtn, &QPushButton::clicked, this, &SecurityWidget::onBackClicked);

    // Title label
    titleLabel = new QLabel(tr("Security"), headerWidget);
    titleLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    background: transparent;"
        "    font-size: 42px;"
        "    font-weight: bold;"
        "    border: none;"
        "}");
    titleLabel->setAlignment(Qt::AlignCenter);

    QWidget *spacer = new QWidget(headerWidget);
    spacer->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");
    spacer->setFixedSize(titleHeight * 0.7, titleHeight * 0.7);

    // Header layout
    QHBoxLayout *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(10, 0, 10, 0);
    headerLayout->setSpacing(0);
    headerLayout->addWidget(backBtn, 0, Qt::AlignLeft | Qt::AlignVCenter);
    headerLayout->addWidget(titleLabel, 1, Qt::AlignCenter);
    headerLayout->addWidget(spacer, 0, Qt::AlignRight | Qt::AlignVCenter);

    // Create scroll area
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setStyleSheet(
        "QScrollArea {"
        "    border: none;"
        "    background: #f5f5f5;"
        "    outline: none;"
        "}"
        "QScrollArea QWidget {"
        "    background: #f5f5f5;"
        "}");

#if QT_CONFIG(opengl)
    QOpenGLWidget *glWidget = new QOpenGLWidget();
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    format.setSamples(0);
    format.setSwapInterval(1);
    glWidget->setFormat(format);
    scrollArea->setViewport(glWidget);
#endif

    // Hide scroll bars completely
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QScroller *scroller = QScroller::scroller(scrollArea->viewport());
    QScrollerProperties properties = scroller->scrollerProperties();
    QVariant overshootPolicy = QVariant::fromValue<QScrollerProperties::OvershootPolicy>(QScrollerProperties::OvershootAlwaysOff);
    properties.setScrollMetric(QScrollerProperties::VerticalOvershootPolicy, overshootPolicy);
    properties.setScrollMetric(QScrollerProperties::HorizontalOvershootPolicy, overshootPolicy);

    scroller->setScrollerProperties(properties);
    scroller->grabGesture(scrollArea->viewport(), QScroller::LeftMouseButtonGesture);

    QWidget *scrollContent = new QWidget();
    scrollContent->setStyleSheet(
        "QWidget {"
        "    background: #f5f5f5;"
        "    border: none;"
        "}");

    mainLayout = new QVBoxLayout(scrollContent);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(8);

    createSecuritySection();

    mainLayout->addStretch(1);
    scrollArea->setWidget(scrollContent);
    scrollArea->setWidgetResizable(true);

    // Enable mouse tracking for scroll events
    setMouseTracking(true);
    scrollArea->viewport()->setMouseTracking(true);

    QVBoxLayout *contentLayout = new QVBoxLayout(this);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    contentLayout->addWidget(headerWidget);
    contentLayout->addWidget(scrollArea);

    setLayout(contentLayout);
    setGeometry(0, 0, screenWidth, screenHeight);

    updateData();
}

void SecurityWidget::createSecuritySection() {
    int itemHeight = screenWidth / 8;
    int padding = screenWidth / 40;
    int editSize = screenWidth / 10;

    // Username Section
    QWidget *usernameWidget = new QWidget();
    usernameWidget->setFixedHeight(itemHeight * 1.8);
    usernameWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *usernameLayout = new QVBoxLayout(usernameWidget);
    usernameLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    usernameLayout->setSpacing(10);

    QLabel *usernameTitleLabel = new QLabel("Username");
    usernameTitleLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");

    usernameEdit = new QLineEdit();
    usernameEdit->setFixedHeight(editSize);
    usernameEdit->setPlaceholderText(tr("Enter username"));
    usernameEdit->setFont(QFont("Ubuntu", 12));
    usernameEdit->setMaxLength(12);  // Giới hạn 12 ký tự
    usernameEdit->setStyleSheet(
        "QLineEdit {"
        "    background: white;"
        "    border: 2px solid rgba(230, 220, 220, 1);"
        "    border-radius: 10px;"
        "    padding: 0px 10px;"
        "    color: rgb(60, 60, 70);"
        "    font-size: 24px;"
        "}"
        "QLineEdit:focus {"
        "    border: 2px solid rgba(255, 100, 100, 1);"
        "}");
    usernameEdit->installEventFilter(this);
    connect(usernameEdit, &QLineEdit::textChanged, this, &SecurityWidget::onEditTextChanged);

    usernameLayout->addWidget(usernameTitleLabel);
    usernameLayout->addWidget(usernameEdit);

    mainLayout->addWidget(usernameWidget);

    // Add separator
    QWidget *separator1 = new QWidget();
    separator1->setFixedHeight(1);
    separator1->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator1);

    // Password Section
    QWidget *passwordWidget = new QWidget();
    passwordWidget->setFixedHeight(itemHeight * 1.8);
    passwordWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *passwordLayout = new QVBoxLayout(passwordWidget);
    passwordLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    passwordLayout->setSpacing(10);

    QLabel *passwordTitleLabel = new QLabel("Password");
    passwordTitleLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");

    passwordEdit = new QLineEdit();
    passwordEdit->setFixedHeight(editSize);
    passwordEdit->setPlaceholderText(tr("Enter password"));
    passwordEdit->setFont(QFont("Ubuntu", 12));
    passwordEdit->setMaxLength(12);  // Giới hạn 12 ký tự
    passwordEdit->setStyleSheet(
        "QLineEdit {"
        "    background: white;"
        "    border: 2px solid rgba(230, 220, 220, 1);"
        "    border-radius: 10px;"
        "    padding: 0px 10px;"
        "    color: rgb(60, 60, 70);"
        "    font-size: 24px;"
        "}"
        "QLineEdit:focus {"
        "    border: 2px solid rgba(255, 100, 100, 1);"
        "}");
    passwordEdit->installEventFilter(this);
    connect(passwordEdit, &QLineEdit::textChanged, this, &SecurityWidget::onPasswordTextChanged);

    passwordLayout->addWidget(passwordTitleLabel);
    passwordLayout->addWidget(passwordEdit);

    mainLayout->addWidget(passwordWidget);

    // Add separator
    QWidget *separator2 = new QWidget();
    separator2->setFixedHeight(1);
    separator2->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator2);

    // Save Config Button
    QWidget *buttonWidget = new QWidget();
    buttonWidget->setFixedHeight(itemHeight * 1.5);
    buttonWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *buttonLayout = new QVBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    buttonLayout->setSpacing(15);

    saveConfigBtn = new QPushButton(tr("Save Config"));
    saveConfigBtn->setFixedHeight(screenWidth / 10);
    saveConfigBtn->setStyleSheet(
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

    connect(saveConfigBtn, &QPushButton::clicked, this, &SecurityWidget::onSaveConfigClicked);

    buttonLayout->addWidget(saveConfigBtn);

    mainLayout->addWidget(buttonWidget);
}

void SecurityWidget::onBackClicked() {
    if (keyBoard) {
        keyBoard->hidePanel();
    }
    emit backRequested();
}

void SecurityWidget::onSaveConfigClicked() {
    QString username = usernameEdit->text().trimmed();
    QString password = passwordEdit->text().trimmed();

    if (database_config_set_string(CONFIG_APP_SETTING_USERNAME, username.toUtf8().constData(), true) < 0) {
        return;
    }
    if (database_config_set_string(CONFIG_APP_SETTING_PASSWORD, password.toUtf8().constData(), true) < 0) {
        return;
    }
    isDataChanged = false;
    updateButtonState();
    if (keyBoard) {
        keyBoard->hidePanel();
    }
}

void SecurityWidget::onEditTextChanged() {
    isDataChanged = true;
    updateButtonState();
}

void SecurityWidget::onPasswordTextChanged(const QString &text) {
    onEditTextChanged();
    if (text.isEmpty()) {
        passwordEdit->setEchoMode(QLineEdit::Normal);
    }
}

void SecurityWidget::updateButtonState() {
    QString username = usernameEdit->text().trimmed();
    QString password = passwordEdit->text().trimmed();

    bool hasEmptyFields = username.isEmpty() || password.isEmpty();

    bool shouldDisable = hasEmptyFields || !isDataChanged;

    saveConfigBtn->setEnabled(!shouldDisable);
}

bool SecurityWidget::eventFilter(QObject *obj, QEvent *e) {
    if ((obj == usernameEdit || obj == passwordEdit) && e->type() == QEvent::MouseButtonPress) {
        if (keyBoard && keyBoard->isHidden()) {
            keyBoard->showPanel();
        }
        if (keyBoard) {
            keyBoard->focusLineEdit(static_cast<QLineEdit *>(obj));
        }
    }
    return QWidget::eventFilter(obj, e);
}

void SecurityWidget::updateData() {
    QString username = USERNAME_DEFAULT;
    QString password = PASSWORD_DEFAULT;
    char value[CONFIG_VALUE_LEN];

    if (database_config_get_string(CONFIG_APP_SETTING_USERNAME, value, CONFIG_VALUE_LEN) == 0) {
        username = QString::fromUtf8(value);
    }
    usernameEdit->setText(username);

    if (database_config_get_string(CONFIG_APP_SETTING_PASSWORD, value, CONFIG_VALUE_LEN) == 0) {
        password = QString::fromUtf8(value);
    }
    passwordEdit->setText(password);
    if (!password.isEmpty()) {
        passwordEdit->setEchoMode(QLineEdit::Password);
    }

    isDataChanged = false;
    updateButtonState();
}
