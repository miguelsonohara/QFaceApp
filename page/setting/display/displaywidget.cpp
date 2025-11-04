#include "displaywidget.h"

#include <rknn_face/database.h>
#include <rknn_face/rockchip.h>

#include <QIcon>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QProgressBar>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>

DisplayWidget::DisplayWidget(int screenWidth, int screenHeight, QWidget *parent)
    : QWidget(parent),
      screenWidth(screenWidth),
      screenHeight(screenHeight) {
    initUI();
}

DisplayWidget::~DisplayWidget() {
}

void DisplayWidget::initUI() {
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
    connect(backBtn, &QPushButton::clicked, this, &DisplayWidget::onBackClicked);

    // Title label
    titleLabel = new QLabel(tr("Display"), headerWidget);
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

    createDisplaySection();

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
}

void DisplayWidget::createDisplaySection() {
    int itemHeight = screenWidth / 8;
    int padding = screenWidth / 40;

    // Brightness Section
    QWidget *brightnessWidget = new QWidget();
    brightnessWidget->setFixedHeight(itemHeight * 2);
    brightnessWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *brightnessLayout = new QVBoxLayout(brightnessWidget);
    brightnessLayout->setContentsMargins(padding * 2, padding * 1.5, padding * 2, padding * 1.5);
    brightnessLayout->setSpacing(30);

    // Brightness Header
    QWidget *brightnessHeader = new QWidget();
    QHBoxLayout *headerLayout = new QHBoxLayout(brightnessHeader);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(15);

    // Brightness Text
    QLabel *brightnessLabel = new QLabel("Brightness");
    brightnessLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");
    brightnessLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    headerLayout->addWidget(brightnessLabel);
    headerLayout->addStretch(1);

    QWidget *brightnessControlWidget = new QWidget();
    QHBoxLayout *controlLayout = new QHBoxLayout(brightnessControlWidget);
    controlLayout->setContentsMargins(padding, 0, padding, 0);
    controlLayout->setSpacing(20);

    QLabel *lowBrightnessIcon = new QLabel();
    int largeIconSize = screenWidth / 18;
    lowBrightnessIcon->setFixedSize(largeIconSize, largeIconSize);
    lowBrightnessIcon->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "}");
    QPixmap lowBulbPixmap(":/images/icon_bulb_low.png");
    if (!lowBulbPixmap.isNull()) {
        lowBrightnessIcon->setPixmap(lowBulbPixmap.scaled(largeIconSize, largeIconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    brightnessSlider = new QSlider(Qt::Horizontal);
    setBrightnessSliderRange();
    setBrightnessSlider();
    brightnessSlider->setMinimumHeight(60);
    brightnessSlider->setStyleSheet(
        "QSlider {"
        "    background: transparent;"
        "    height: 60px;"
        "    min-height: 60px;"
        "    max-height: 60px;"
        "}"
        "QSlider::groove:horizontal {"
        "    border: 1px solid #c0c0c0;"
        "    height: 20px;"
        "    background: #f0f0f0;"
        "    border-radius: 10px;"
        "}"
        "QSlider::handle:horizontal {"
        "    background: #ff3232;"
        "    border: 1px solid #c0c0c0;"
        "    width: 40px;"
        "    height: 40px;"
        "    border-radius: 20px;"
        "    margin: -11px 0;"
        "}"
        "QSlider::sub-page:horizontal {"
        "    background: #ff3232;"
        "    border-radius: 10px;"
        "}");

    QLabel *highBrightnessIcon = new QLabel();
    highBrightnessIcon->setFixedSize(largeIconSize, largeIconSize);
    highBrightnessIcon->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "}");
    QPixmap highBulbPixmap(":/images/icon_bulb_high.png");
    if (!highBulbPixmap.isNull()) {
        highBrightnessIcon->setPixmap(highBulbPixmap.scaled(largeIconSize,
                                                            largeIconSize,
                                                            Qt::KeepAspectRatio,
                                                            Qt::SmoothTransformation));
    }

    controlLayout->addWidget(lowBrightnessIcon);
    controlLayout->addWidget(brightnessSlider, 1);
    controlLayout->addWidget(highBrightnessIcon);

    connect(brightnessSlider, &QSlider::valueChanged, this, &DisplayWidget::onBrightnessChanged);

    brightnessLayout->addWidget(brightnessHeader);
    brightnessLayout->addWidget(brightnessControlWidget);

    mainLayout->addWidget(brightnessWidget);

    // Add separator
    QWidget *separator1 = new QWidget();
    separator1->setFixedHeight(1);
    separator1->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator1);

    // Flash LED Section
    QWidget *flashWidget = new QWidget();
    flashWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *flashLayout = new QVBoxLayout(flashWidget);
    flashLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    flashLayout->setSpacing(15);

    // Flash LED Header
    QLabel *flashLabel = new QLabel("Flash LED");
    flashLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "    margin-bottom: 20px;"
        "}");
    flashLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    flashLayout->addWidget(flashLabel);

    // Flash LED Mode Options
    autoFlashCheckBox = new QCheckBox("Auto");
    flashOnCheckBox = new QCheckBox("On");
    flashOffCheckBox = new QCheckBox("Off");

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
        "}";

    autoFlashCheckBox->setStyleSheet(checkboxStyle);
    flashOnCheckBox->setStyleSheet(checkboxStyle);
    flashOffCheckBox->setStyleSheet(checkboxStyle);

    flashModeGroup = new QButtonGroup(this);
    flashModeGroup->setExclusive(true);
    flashModeGroup->addButton(flashOffCheckBox, 0);
    flashModeGroup->addButton(autoFlashCheckBox, 1);
    flashModeGroup->addButton(flashOnCheckBox, 2);

    // Add note labels
    QLabel *autoNoteLabel = new QLabel("Automatically turn on when person detected in low light environment");
    QLabel *onNoteLabel = new QLabel("Always turn on when person detected");
    QLabel *offNoteLabel = new QLabel("Never turn on when person detected");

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

    autoNoteLabel->setStyleSheet(noteStyle);
    onNoteLabel->setStyleSheet(noteStyle);
    offNoteLabel->setStyleSheet(noteStyle);
    autoNoteLabel->setWordWrap(true);
    onNoteLabel->setWordWrap(true);
    offNoteLabel->setWordWrap(true);

    // Connect signals
    connect(flashModeGroup, QOverload<QAbstractButton *>::of(&QButtonGroup::buttonClicked),
            this, &DisplayWidget::onFlashModeChanged);

    // Add to layout
    flashLayout->addWidget(autoFlashCheckBox);
    flashLayout->addWidget(autoNoteLabel);
    flashLayout->addWidget(flashOnCheckBox);
    flashLayout->addWidget(onNoteLabel);
    flashLayout->addWidget(flashOffCheckBox);
    flashLayout->addWidget(offNoteLabel);

    setFlashLedCheckBox();

    mainLayout->addWidget(flashWidget);
}

void DisplayWidget::onBackClicked() {
    emit backRequested();
}

void DisplayWidget::onBrightnessChanged(int value) {
    rockchip_set_brightness(value);
}

void DisplayWidget::onFlashModeChanged(QAbstractButton *button) {
    int mode = flashModeGroup->id(button);
    if (mode > 2) {
        return;
    }
    if (database_config_set_int(CONFIG_FLASH_LED, mode, true) == 0) {
        emit changeSettingRequested();
    }
}

void DisplayWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        event->accept();
    }
}

void DisplayWidget::setBrightnessSlider() {
    int brightness;
    if (rockchip_get_brightness(&brightness) < 0) {
        brightness = 0;
    }
    brightnessSlider->setValue(brightness);
}

void DisplayWidget::setBrightnessSliderRange() {
    int maxBrightness;
    if (rockchip_get_max_brightness(&maxBrightness) < 0) {
        maxBrightness = 256;
    }
    brightnessSlider->setRange(1, maxBrightness - 1);
}

void DisplayWidget::setFlashLedCheckBox() {
    int mode = database_config_get_int(CONFIG_FLASH_LED, 1);
    switch (mode) {
    case 0:
        flashOffCheckBox->setChecked(true);
        break;
    case 1:
        autoFlashCheckBox->setChecked(true);
        break;
    case 2:
        flashOnCheckBox->setChecked(true);
        break;
    default:
        break;
    }
}
