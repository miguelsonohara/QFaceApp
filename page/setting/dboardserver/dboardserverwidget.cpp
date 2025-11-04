#include "dboardserverwidget.h"

#include <rknn_face/database.h>
#include <rknn_face/dboard_monitor.h>

#include <QIcon>
#include <QIntValidator>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>
#include <QTimer>

#include "module/keyboard/qtkeyboard.h"

DBoardServerWidget::DBoardServerWidget(int screenWidth, int screenHeight, QWidget *parent)
    : QWidget(parent),
      keyBoard(nullptr),
      screenWidth(screenWidth),
      screenHeight(screenHeight),
      isDataChanged(false) {
    initUI();
}

DBoardServerWidget::~DBoardServerWidget() {
}

void DBoardServerWidget::initUI() {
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
    connect(backBtn, &QPushButton::clicked, this, &DBoardServerWidget::onBackClicked);

    // Title label
    titleLabel = new QLabel(tr("DBoard Server"), headerWidget);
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

    createConnectionSection();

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

void DBoardServerWidget::createConnectionSection() {
    int itemHeight = screenWidth / 8;
    int padding = screenWidth / 40;
    int editSize = screenWidth / 10;

    // Connection Status Section
    QWidget *statusWidget = new QWidget();
    statusWidget->setFixedHeight(itemHeight);
    statusWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QHBoxLayout *statusLayout = new QHBoxLayout(statusWidget);
    statusLayout->setContentsMargins(padding * 2, 0, padding * 2, 0);
    statusLayout->setSpacing(15);

    statusLabel = new QLabel("Connection Status");
    statusLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");

    statusValueLabel = new QLabel("Offline");
    statusValueLabel->setStyleSheet(
        "QLabel {"
        "    color: #ff3232;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");
    statusValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    statusLayout->addWidget(statusLabel);
    statusLayout->addStretch(1);
    statusLayout->addWidget(statusValueLabel);

    mainLayout->addWidget(statusWidget);

    // Add separator
    QWidget *separator1 = new QWidget();
    separator1->setFixedHeight(1);
    separator1->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator1);

    // Host Section
    QWidget *hostWidget = new QWidget();
    hostWidget->setFixedHeight(itemHeight * 1.8);
    hostWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *hostLayout = new QVBoxLayout(hostWidget);
    hostLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    hostLayout->setSpacing(10);

    QLabel *hostTitleLabel = new QLabel("Host");
    hostTitleLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");

    hostEdit = new QLineEdit();
    hostEdit->setFixedHeight(editSize);
    hostEdit->setPlaceholderText(tr("Enter DBoard server host (e.g., dboard.com.vn)"));
    hostEdit->setFont(QFont("Ubuntu", 12));
    hostEdit->setMaxLength(64);
    hostEdit->setStyleSheet(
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
    hostEdit->installEventFilter(this);
    connect(hostEdit, &QLineEdit::textChanged, this, &DBoardServerWidget::onEditTextChanged);

    hostLayout->addWidget(hostTitleLabel);
    hostLayout->addWidget(hostEdit);

    mainLayout->addWidget(hostWidget);

    // Add separator
    QWidget *separator2 = new QWidget();
    separator2->setFixedHeight(1);
    separator2->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator2);

    // Access Token Section
    QWidget *accessTokenWidget = new QWidget();
    accessTokenWidget->setFixedHeight(itemHeight * 1.8);
    accessTokenWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *accessTokenLayout = new QVBoxLayout(accessTokenWidget);
    accessTokenLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    accessTokenLayout->setSpacing(10);

    QLabel *accessTokenTitleLabel = new QLabel("Access Token");
    accessTokenTitleLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");

    accessTokenEdit = new QLineEdit();
    accessTokenEdit->setFixedHeight(editSize);
    accessTokenEdit->setPlaceholderText(tr("Enter your access token"));
    accessTokenEdit->setFont(QFont("Ubuntu", 12));
    accessTokenEdit->setMaxLength(64);
    accessTokenEdit->setStyleSheet(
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
    accessTokenEdit->installEventFilter(this);
    connect(accessTokenEdit, &QLineEdit::textChanged, this, &DBoardServerWidget::onAccessTokenTextChanged);

    accessTokenLayout->addWidget(accessTokenTitleLabel);
    accessTokenLayout->addWidget(accessTokenEdit);

    mainLayout->addWidget(accessTokenWidget);

    // Add separator
    QWidget *separator3 = new QWidget();
    separator3->setFixedHeight(1);
    separator3->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator3);

    // Port Section
    QWidget *portWidget = new QWidget();
    portWidget->setFixedHeight(itemHeight * 1.8);
    portWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *portLayout = new QVBoxLayout(portWidget);
    portLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    portLayout->setSpacing(10);

    QLabel *portTitleLabel = new QLabel("Port");
    portTitleLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");

    portEdit = new QLineEdit();
    portEdit->setFixedHeight(editSize);
    portEdit->setPlaceholderText(tr("Enter port number (1 -> 65535)"));
    portEdit->setFont(QFont("Ubuntu", 12));
    portEdit->setMaxLength(5);
    portEdit->setValidator(new QIntValidator(1, 65535, this));  // Validator for port number
    portEdit->setStyleSheet(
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
    portEdit->installEventFilter(this);
    connect(portEdit, &QLineEdit::textChanged, this, &DBoardServerWidget::onEditTextChanged);

    portLayout->addWidget(portTitleLabel);
    portLayout->addWidget(portEdit);

    mainLayout->addWidget(portWidget);

    // Add separator
    QWidget *separator4 = new QWidget();
    separator4->setFixedHeight(1);
    separator4->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator4);

    // Test Connection Button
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

    testConnectionBtn = new QPushButton(tr("Check Connection"));
    testConnectionBtn->setFixedHeight(screenWidth / 10);
    testConnectionBtn->setStyleSheet(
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

    connect(testConnectionBtn, &QPushButton::clicked, this, &DBoardServerWidget::onTestConnectionClicked);

    buttonLayout->addWidget(testConnectionBtn);

    mainLayout->addWidget(buttonWidget);
}

void DBoardServerWidget::onBackClicked() {
    if (keyBoard) {
        keyBoard->hidePanel();
    }
    emit backRequested();
}

void DBoardServerWidget::onTestConnectionClicked() {
    QString buttonText = testConnectionBtn->text();

    if (buttonText == tr("Check Connection")) {
        testConnection();
    } else if (buttonText == tr("Save Config")) {
        if (database_config_set_string(CONFIG_DBOARD_HOST, host.toUtf8().constData(), true) < 0) {
            return;
        }
        if (database_config_set_string(CONFIG_DBOARD_ACCESS_TOKEN, accessToken.toUtf8().constData(), true) < 0) {
            return;
        }
        if (database_config_set_int(CONFIG_DBOARD_PORT, port.toInt(), true) < 0) {
            return;
        }
        bool saveSuccess = dboardUpdateConfig();
        if (saveSuccess) {
            testConnectionBtn->setText(tr("Check Connection"));
            isDataChanged = false;
            updateButtonState();
        }
    }
}

void DBoardServerWidget::onEditTextChanged() {
    isDataChanged = true;
    updateButtonState();
}

void DBoardServerWidget::onAccessTokenTextChanged(const QString &text) {
    onEditTextChanged();
    if (text.isEmpty()) {
        accessTokenEdit->setEchoMode(QLineEdit::Normal);
    }
}

void DBoardServerWidget::updateButtonState() {
    QString host = hostEdit->text().trimmed();
    QString accessToken = accessTokenEdit->text().trimmed();
    QString port = portEdit->text().trimmed();

    bool hasEmptyFields = host.isEmpty() || accessToken.isEmpty() || port.isEmpty();

    bool shouldDisable = hasEmptyFields || !isDataChanged;

    testConnectionBtn->setEnabled(!shouldDisable);
}

bool DBoardServerWidget::eventFilter(QObject *obj, QEvent *e) {
    if ((obj == hostEdit || obj == accessTokenEdit || obj == portEdit) && e->type() == QEvent::MouseButtonPress) {
        if (keyBoard && keyBoard->isHidden()) {
            keyBoard->showPanel();
        }
        if (keyBoard) {
            keyBoard->focusLineEdit(static_cast<QLineEdit *>(obj));
        }
    }
    return QWidget::eventFilter(obj, e);
}

void DBoardServerWidget::updateConnectionStatus(int status) {
    switch (status) {
    case 0:
        statusValueLabel->setText("Offline");
        statusValueLabel->setStyleSheet(
            "QLabel {"
            "    color: #ff3232;"
            "    font-size: 28px;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
        break;
    case 1:
        statusValueLabel->setText("Online");
        statusValueLabel->setStyleSheet(
            "QLabel {"
            "    color: #32cd32;"
            "    font-size: 28px;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
        break;
    case 2:
        statusValueLabel->setText("Connecting ...");
        statusValueLabel->setStyleSheet(
            "QLabel {"
            "    color: #f5aa42;"
            "    font-size: 28px;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
        break;
    default:
        break;
    }
}

void DBoardServerWidget::testConnection() {
    host = hostEdit->text().trimmed();
    accessToken = accessTokenEdit->text().trimmed();
    port = portEdit->text().trimmed();

    if (host.isEmpty() || accessToken.isEmpty() || port.isEmpty()) {
        updateConnectionStatus(0);
        return;
    }
    updateConnectionStatus(2);
    isDataChanged = false;
    updateButtonState();
    QTimer::singleShot(500, this, [this]() {
        bool success = dboardCheckConnection(host.toStdString(), accessToken.toStdString(), port.toInt());
        updateConnectionStatus(success ? 1 : 0);
        if (success) {
            testConnectionBtn->setText(tr("Save Config"));
            isDataChanged = true;
            updateButtonState();
        }
    });
}

void DBoardServerWidget::updateData() {
    char value[CONFIG_VALUE_LEN];
    if (database_config_get_string(CONFIG_DBOARD_HOST, value, CONFIG_VALUE_LEN) == 0) {
        hostEdit->setText(QString::fromUtf8(value));
    }
    if (database_config_get_string(CONFIG_DBOARD_ACCESS_TOKEN, value, CONFIG_VALUE_LEN) == 0) {
        QString token = QString::fromUtf8(value);
        accessTokenEdit->setText(token);
        if (!token.isEmpty()) {
            accessTokenEdit->setEchoMode(QLineEdit::Password);
        }
    }
    int port = database_config_get_int(CONFIG_DBOARD_PORT, 1883);
    portEdit->setText(QString::number(port));
    updateConnectionStatus(dboardIsConnected() ? 1 : 0);
    isDataChanged = false;
    updateButtonState();
}
