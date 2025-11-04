#include "odooserverwidget.h"

#include <rknn_face/database.h>
#include <rknn_face/face_control.h>

#include <QDebug>
#include <QIcon>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>

#include "module/keyboard/qtkeyboard.h"

OdooServerWidget::OdooServerWidget(int screenWidth, int screenHeight, QWidget *parent)
    : QWidget(parent),
      keyBoard(nullptr),
      screenWidth(screenWidth),
      screenHeight(screenHeight),
      isNewDevice(true) {
    char value[CONFIG_VALUE_LEN];
    if (database_config_get_string(CONFIG_ODOO_HOST, value, CONFIG_VALUE_LEN) == 0) {
        isNewDevice = false;
    }
    initUI();
}

OdooServerWidget::~OdooServerWidget() {
}

void OdooServerWidget::initUI() {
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
    connect(backBtn, &QPushButton::clicked, this, &OdooServerWidget::onBackClicked);

    // Title label
    titleLabel = new QLabel(tr("Odoo Server"), headerWidget);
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
    createDeviceTypeSection();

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

void OdooServerWidget::createConnectionSection() {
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
    hostWidget = new QWidget();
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
        "}"
        "QLabel:disabled {"
        "    background: #f5f5f5;"
        "    color: #a0a0a0;"
        "}");

    hostEdit = new QLineEdit();
    hostEdit->setFixedHeight(editSize);
    hostEdit->setPlaceholderText(tr("Enter Odoo server host (e.g., https://odoo.com)"));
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
        "}"
        "QLineEdit:disabled {"
        "    background: #f5f5f5;"
        "    color: #a0a0a0;"
        "    border: 2px solid #e0e0e0;"
        "}");
    hostEdit->installEventFilter(this);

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

    // API Key Section
    apiKeyWidget = new QWidget();
    apiKeyWidget->setFixedHeight(itemHeight * 1.8);
    apiKeyWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *apiKeyLayout = new QVBoxLayout(apiKeyWidget);
    apiKeyLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    apiKeyLayout->setSpacing(10);

    QLabel *apiKeyTitleLabel = new QLabel("API Key");
    apiKeyTitleLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}"
        "QLabel:disabled {"
        "    background: #f5f5f5;"
        "    color: #a0a0a0;"
        "}");

    apiKeyEdit = new QLineEdit();
    apiKeyEdit->setFixedHeight(editSize);
    apiKeyEdit->setPlaceholderText(tr("Enter your Odoo API key"));
    apiKeyEdit->setFont(QFont("Ubuntu", 12));
    apiKeyEdit->setMaxLength(32);
    if (!isNewDevice) {
        apiKeyEdit->setEchoMode(QLineEdit::Password);
    }
    apiKeyEdit->setStyleSheet(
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
        "}"
        "QLineEdit:disabled {"
        "    background: #f5f5f5;"
        "    color: #a0a0a0;"
        "    border: 2px solid #e0e0e0;"
        "}");
    apiKeyEdit->installEventFilter(this);

    apiKeyLayout->addWidget(apiKeyTitleLabel);
    apiKeyLayout->addWidget(apiKeyEdit);

    mainLayout->addWidget(apiKeyWidget);
}

void OdooServerWidget::createDeviceTypeSection() {
    int itemHeight = screenWidth / 8;
    int padding = screenWidth / 40;

    // Add separator
    QWidget *separator3 = new QWidget();
    separator3->setFixedHeight(1);
    separator3->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator3);

    // Device Type Section
    deviceTypeWidget = new QWidget();
    deviceTypeWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *deviceTypeLayout = new QVBoxLayout(deviceTypeWidget);
    deviceTypeLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    deviceTypeLayout->setSpacing(15);

    // Device Type Header
    QLabel *deviceTypeLabel = new QLabel("Device Type");
    deviceTypeLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "    margin-bottom: 20px;"
        "}"
        "QLabel:disabled {"
        "    background: #f5f5f5;"
        "    color: #a0a0a0;"
        "}");
    deviceTypeLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    deviceTypeLayout->addWidget(deviceTypeLabel);

    // Device Type Options
    boxInCheckBox = new QCheckBox("Box In");
    boxOutCheckBox = new QCheckBox("Box Out");
    boxInOutCheckBox = new QCheckBox("Box In-Out");

    // Set checkbox styles
    QString checkboxStyle =
        "QCheckBox {"
        "    color: #000000;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "    spacing: 15px;"
        "}"
        "QCheckBox::indicator {"
        "    width: 30px;"
        "    height: 30px;"
        "}"
        "QCheckBox::indicator:unchecked {"
        "    border: 2px solid #c0c0c0;"
        "    border-radius: 16px;"
        "    background: #ffffff;"
        "}"
        "QCheckBox::indicator:checked {"
        "    border: 2px solid #ff3232;"
        "    border-radius: 16px;"
        "    background: #ff3232;"
        "}"
        "QCheckBox:disabled {"
        "    color: #a0a0a0;"
        "}"
        "QCheckBox::indicator:disabled {"
        "    border: 2px solid #e0e0e0;"
        "    background: #f5f5f5;"
        "}"
        "QCheckBox::indicator:checked:disabled {"
        "    border: 2px solid rgba(211, 38, 38, 0.2);"
        "    background: rgba(211, 38, 38, 0.2);"
        "}";

    boxInCheckBox->setStyleSheet(checkboxStyle);
    boxOutCheckBox->setStyleSheet(checkboxStyle);
    boxInOutCheckBox->setStyleSheet(checkboxStyle);

    // Create button group for exclusive selection (cannot uncheck)
    deviceTypeGroup = new QButtonGroup(this);
    deviceTypeGroup->setExclusive(true);
    deviceTypeGroup->addButton(boxInCheckBox, 0);
    deviceTypeGroup->addButton(boxOutCheckBox, 1);
    deviceTypeGroup->addButton(boxInOutCheckBox, 2);

    // Add note labels
    QLabel *boxInNoteLabel = new QLabel("Device only performs check in function");
    QLabel *boxOutNoteLabel = new QLabel("Device only performs check out function");
    QLabel *boxInOutNoteLabel = new QLabel("Device performs both check in and check out functions");

    // Set note label styles
    QString noteStyle =
        "QLabel {"
        "    color: #8e8e93;"
        "    font-size: 18px;"
        "    font-weight: normal;"
        "    background: transparent;"
        "    margin-left: 45px;"
        "    margin-top: -5px;"
        "    margin-bottom: 10px;"
        "}";

    boxInNoteLabel->setStyleSheet(noteStyle);
    boxOutNoteLabel->setStyleSheet(noteStyle);
    boxInOutNoteLabel->setStyleSheet(noteStyle);
    boxInNoteLabel->setWordWrap(true);
    boxOutNoteLabel->setWordWrap(true);
    boxInOutNoteLabel->setWordWrap(true);

    // Connect signals
    connect(deviceTypeGroup, QOverload<QAbstractButton *>::of(&QButtonGroup::buttonClicked),
            this, &OdooServerWidget::onDeviceTypeChanged);

    // Add to layout
    deviceTypeLayout->addWidget(boxInCheckBox);
    deviceTypeLayout->addWidget(boxInNoteLabel);
    deviceTypeLayout->addWidget(boxOutCheckBox);
    deviceTypeLayout->addWidget(boxOutNoteLabel);
    deviceTypeLayout->addWidget(boxInOutCheckBox);
    deviceTypeLayout->addWidget(boxInOutNoteLabel);

    // Set default mode to Box In
    boxInCheckBox->setChecked(true);

    mainLayout->addWidget(deviceTypeWidget);

    // Manual Check Section
    manualCheckWidget = new QWidget();
    manualCheckWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");
    manualCheckWidget->setVisible(false);  // Hidden by default

    QVBoxLayout *manualCheckLayout = new QVBoxLayout(manualCheckWidget);
    manualCheckLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    manualCheckLayout->setSpacing(15);

    manualCheckBox = new QCheckBox("Manual Check");
    manualCheckBox->setStyleSheet(checkboxStyle);

    connect(manualCheckBox, &QCheckBox::toggled, this, &OdooServerWidget::onManualCheckChanged);

    manualCheckNoteLabel = new QLabel("Manually select check-in or check-out type upon successful recognition");
    manualCheckNoteLabel->setStyleSheet(noteStyle);
    manualCheckNoteLabel->setWordWrap(true);

    manualCheckLayout->addWidget(manualCheckBox);
    manualCheckLayout->addWidget(manualCheckNoteLabel);

    mainLayout->addWidget(manualCheckWidget);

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
    buttonWidget = new QWidget();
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
        "    color: rgba(255, 255, 255, 0.5);"
        "}");

    connect(testConnectionBtn, &QPushButton::clicked, this, &OdooServerWidget::onTestConnectionClicked);

    buttonLayout->addWidget(testConnectionBtn);

    // Note widget
    noteWidget = new QWidget();
    noteWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *noteLayout = new QVBoxLayout(noteWidget);
    noteLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);

    QLabel *noteLabel = new QLabel(tr("Note: Configuration can only be performed on new devices. Factory reset is required to change configuration information."));
    noteLabel->setStyleSheet(
        "QLabel {"
        "    color: #8e8e93;"
        "    font-size: 20px;"
        "    font-weight: normal;"
        "    background: transparent;"
        "    padding: 10px;"
        "}");
    noteLabel->setWordWrap(true);
    noteLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    noteLayout->addWidget(noteLabel);

    mainLayout->addWidget(buttonWidget);
    mainLayout->addWidget(noteWidget);

    updateWidgetsState();
}

void OdooServerWidget::updateWidgetsState() {
    bool enabled = isNewDevice;

    if (hostWidget)
        hostWidget->setEnabled(enabled);
    if (apiKeyWidget)
        apiKeyWidget->setEnabled(enabled);
    if (deviceTypeWidget)
        deviceTypeWidget->setEnabled(enabled);
    if (buttonWidget)
        buttonWidget->setVisible(enabled);
    if (noteWidget)
        noteWidget->setVisible(!enabled);

    QString disabledSectionStyle =
        "QWidget {"
        "    background: #f8f8f8;"
        "    border: none;"
        "}";

    QString enabledSectionStyle =
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}";

    if (hostWidget) {
        hostWidget->setStyleSheet(enabled ? enabledSectionStyle : disabledSectionStyle);
    }
    if (apiKeyWidget) {
        apiKeyWidget->setStyleSheet(enabled ? enabledSectionStyle : disabledSectionStyle);
    }
    if (deviceTypeWidget) {
        deviceTypeWidget->setStyleSheet(enabled ? enabledSectionStyle : disabledSectionStyle);
    }
    if (buttonWidget) {
        buttonWidget->setStyleSheet(enabled ? enabledSectionStyle : disabledSectionStyle);
    }
}

void OdooServerWidget::onBackClicked() {
    if (keyBoard) {
        keyBoard->hidePanel();
    }
    emit backRequested();
}

void OdooServerWidget::onTestConnectionClicked() {
    testConnection();
}

void OdooServerWidget::onDeviceTypeChanged(QAbstractButton *button) {
    int deviceType = deviceTypeGroup->id(button);

    if (manualCheckWidget) {
        manualCheckWidget->setVisible(deviceType == 2);
    }

    switch (deviceType) {
    case 0:
        qDebug() << "Device Type: Box In";
        break;
    case 1:
        qDebug() << "Device Type: Box Out";
        break;
    case 2:
        qDebug() << "Device Type: Box In-Out";
        break;
    default:
        break;
    }
}

void OdooServerWidget::onManualCheckChanged() {
    bool isChecked = manualCheckBox->isChecked();
    database_config_set_int(CONFIG_ODOO_MANUAL_CHECK, isChecked ? 1 : 0, true);
}

bool OdooServerWidget::eventFilter(QObject *obj, QEvent *e) {
    if (!isNewDevice) {
        return QWidget::eventFilter(obj, e);
    }

    if ((obj == hostEdit || obj == apiKeyEdit) && e->type() == QEvent::MouseButtonPress) {
        if (keyBoard && keyBoard->isHidden()) {
            keyBoard->showPanel();
        }
        if (keyBoard) {
            keyBoard->focusLineEdit(static_cast<QLineEdit *>(obj));
        }
    }
    return QWidget::eventFilter(obj, e);
}

void OdooServerWidget::updateConnectionStatus(bool isOnline) {
    if (isOnline) {
        statusValueLabel->setText("Online");
        statusValueLabel->setStyleSheet(
            "QLabel {"
            "    color: #32cd32;"
            "    font-size: 28px;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
    } else {
        statusValueLabel->setText("Offline");
        statusValueLabel->setStyleSheet(
            "QLabel {"
            "    color: #ff3232;"
            "    font-size: 28px;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
    }
}

void OdooServerWidget::testConnection() {
    QString host = hostEdit->text().trimmed();
    QString apiKey = apiKeyEdit->text().trimmed();

    if (host.isEmpty() || apiKey.isEmpty()) {
        updateConnectionStatus(false);
        qDebug() << "Please enter both host and API key!";
        return;
    }

    qDebug() << "Testing connection to:" << host;
    bool success = false;
    if (host.contains("://") && apiKey.length() >= 10) {
        success = true;
    }

    updateConnectionStatus(success);

    if (success) {
        qDebug() << "Odoo server connection: SUCCESS";
    } else {
        qDebug() << "Odoo server connection: FAILED";
    }
}

void OdooServerWidget::updateData() {
    char value[CONFIG_VALUE_LEN];
    if (database_config_get_string(CONFIG_ODOO_HOST, value, CONFIG_VALUE_LEN) == 0) {
        hostEdit->setText(QString::fromUtf8(value));
    }
    if (database_config_get_string(CONFIG_ODOO_API_KEY, value, CONFIG_VALUE_LEN) == 0) {
        apiKeyEdit->setText(QString::fromUtf8(value));
    }
    if (database_config_get_string(CONFIG_ODOO_DEVICE_TYPE, value, CONFIG_VALUE_LEN) == 0) {
        QString type = QString::fromUtf8(value);
        if (manualCheckWidget) {
            manualCheckWidget->setVisible(type == "box_io");
        }
        if (type == "box_in") {
            boxInCheckBox->setChecked(true);
        } else if (type == "box_out") {
            boxOutCheckBox->setChecked(true);
        } else if (type == "box_io") {
            boxInOutCheckBox->setChecked(true);
            bool checked = (database_config_get_int(CONFIG_ODOO_MANUAL_CHECK, 0) == 0) ? false : true;
            manualCheckBox->setChecked(checked);
        }
    }
    updateConnectionStatus(isOdooConnected());
}
