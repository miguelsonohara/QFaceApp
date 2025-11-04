#include "soundwidget.h"

#include <rknn_face/rockchip.h>

#include <QIcon>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>

SoundWidget::SoundWidget(int screenWidth, int screenHeight, QWidget *parent)
    : QWidget(parent),
      screenWidth(screenWidth),
      screenHeight(screenHeight) {
    initUI();
}

SoundWidget::~SoundWidget() {
}

void SoundWidget::initUI() {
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
    connect(backBtn, &QPushButton::clicked, this, &SoundWidget::onBackClicked);

    // Title label
    titleLabel = new QLabel(tr("Sound"), headerWidget);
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

    createSoundSection();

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

void SoundWidget::createSoundSection() {
    int itemHeight = screenWidth / 8;
    int padding = screenWidth / 40;

    // Volume Section
    QWidget *volumeWidget = new QWidget();
    volumeWidget->setFixedHeight(itemHeight * 2);
    volumeWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *volumeLayout = new QVBoxLayout(volumeWidget);
    volumeLayout->setContentsMargins(padding * 2, padding * 1.5, padding * 2, padding * 1.5);
    volumeLayout->setSpacing(30);

    // Volume Header
    QWidget *volumeHeader = new QWidget();
    QHBoxLayout *headerLayout = new QHBoxLayout(volumeHeader);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(15);

    // Volume Text
    QLabel *volumeLabel = new QLabel("Volume");
    volumeLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");
    volumeLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    headerLayout->addWidget(volumeLabel);
    headerLayout->addStretch(1);

    QWidget *volumeControlWidget = new QWidget();
    QHBoxLayout *controlLayout = new QHBoxLayout(volumeControlWidget);
    controlLayout->setContentsMargins(padding, 0, padding, 0);
    controlLayout->setSpacing(20);

    // Volume Low Icon
    QLabel *volumeLowIcon = new QLabel();
    int largeIconSize = screenWidth / 18;
    volumeLowIcon->setFixedSize(largeIconSize, largeIconSize);
    volumeLowIcon->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "}");
    QPixmap volumeLowPixmap(":/images/icon_volume_low.png");
    if (!volumeLowPixmap.isNull()) {
        volumeLowIcon->setPixmap(volumeLowPixmap.scaled(largeIconSize, largeIconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    // Volume Slider
    volumeSlider = new QSlider(Qt::Horizontal);
    volumeSlider->setRange(0, 100);
    setVolumeSlider();
    volumeSlider->setMinimumHeight(60);
    volumeSlider->setStyleSheet(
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

    // Volume High Icon
    QLabel *volumeHighIcon = new QLabel();
    volumeHighIcon->setFixedSize(largeIconSize, largeIconSize);
    volumeHighIcon->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "}");
    QPixmap volumeHighPixmap(":/images/icon_volume_high.png");
    if (!volumeHighPixmap.isNull()) {
        volumeHighIcon->setPixmap(volumeHighPixmap.scaled(largeIconSize,
                                                          largeIconSize,
                                                          Qt::KeepAspectRatio,
                                                          Qt::SmoothTransformation));
    }

    controlLayout->addWidget(volumeLowIcon);
    controlLayout->addWidget(volumeSlider, 1);
    controlLayout->addWidget(volumeHighIcon);

    connect(volumeSlider, &QSlider::sliderReleased, this, &SoundWidget::onVolumeSliderReleased);

    volumeLayout->addWidget(volumeHeader);
    volumeLayout->addWidget(volumeControlWidget);

    mainLayout->addWidget(volumeWidget);

    // Add separator
    QWidget *separator1 = new QWidget();
    separator1->setFixedHeight(1);
    separator1->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator1);
}

void SoundWidget::onBackClicked() {
    emit backRequested();
}

void SoundWidget::onVolumeSliderReleased() {
    int value = volumeSlider->value();
    rockchip_set_volume(value);
}

void SoundWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        event->accept();
    }
}

void SoundWidget::setVolumeSlider() {
    int value;
    if (rockchip_get_volume(&value) < 0) {
        value = 0;
    }
    volumeSlider->setValue(value);
}
