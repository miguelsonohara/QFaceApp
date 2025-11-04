#include "deviceinfowidget.h"

#include <rknn_face/rockchip.h>
#include <rknn_face/version.h>
#include <rknn_face/wifi_setting.h>

#include <QDebug>
#include <QIcon>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>

DeviceInfoWidget::DeviceInfoWidget(int screenWidth, int screenHeight, QWidget *parent)
    : QWidget(parent), screenWidth(screenWidth), screenHeight(screenHeight) {
    initUI();
}

DeviceInfoWidget::~DeviceInfoWidget() {
}

void DeviceInfoWidget::initUI() {
    QFont font("Ubuntu", 12);
    int titleHeight = screenWidth / 6;

    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(
        "QWidget {"
        "   background-color: white;"
        "}");

    // Header widget with back button and title
    QWidget *headerWidget = new QWidget(this);
    headerWidget->setFixedHeight(titleHeight);
    headerWidget->setStyleSheet(
        "QWidget {"
        "    background: transparent;"
        "    border: none;"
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
    connect(backBtn, &QPushButton::clicked, this, &DeviceInfoWidget::onBackClicked);

    // Title label
    titleLabel = new QLabel(tr("Device Info"), headerWidget);
    titleLabel->setStyleSheet(
        "QLabel {"
        "    color: black;"
        "    background: transparent;"
        "    font-size: 42px;"
        "    font-weight: bold;"
        "    border: none;"
        "}");
    titleLabel->setAlignment(Qt::AlignCenter);

    QWidget *spacer = new QWidget(headerWidget);
    spacer->setFixedSize(titleHeight * 0.7, titleHeight * 0.7);

    // Header layout
    QHBoxLayout *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(10, 0, 10, 0);
    headerLayout->setSpacing(0);
    headerLayout->addWidget(backBtn, 0, Qt::AlignLeft | Qt::AlignVCenter);
    headerLayout->addWidget(titleLabel, 1, Qt::AlignCenter);
    headerLayout->addWidget(spacer, 0, Qt::AlignRight | Qt::AlignVCenter);

    // Create scroll area
    scrollArea = new QScrollArea(this);
    scrollArea->setStyleSheet(
        "QScrollArea {"
        "    border: none;"
        "    background: white;"
        "    outline: none;"
        "}"
        "QScrollArea QWidget {"
        "    background: white;"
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

    scrollContent = new QWidget();
    scrollContent->setStyleSheet(
        "QWidget {"
        "    background: white;"
        "    border: none;"
        "}");

    infoLayout = new QVBoxLayout(scrollContent);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(2);

    createDeviceInfo();

    infoLayout->addStretch(1);
    scrollArea->setWidget(scrollContent);
    scrollArea->setWidgetResizable(true);

    // Enable mouse tracking for scroll events
    setMouseTracking(true);
    scrollArea->viewport()->setMouseTracking(true);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(headerWidget);
    mainLayout->addWidget(scrollArea);

    setLayout(mainLayout);
    setGeometry(0, 0, screenWidth, screenHeight);
}

void DeviceInfoWidget::createInfoItem(const QString &label, const QString &value, bool isHeader) {
    int itemHeight = screenWidth / 7;
    int padding = screenWidth / 40;

    QWidget *itemWidget = new QWidget();
    itemWidget->setFixedHeight(itemHeight);

    QHBoxLayout *itemLayout = new QHBoxLayout(itemWidget);
    itemLayout->setContentsMargins(padding * 2, 0, padding * 2, 0);
    itemLayout->setSpacing(0);

    // Label
    QLabel *labelWidget = new QLabel(label);
    if (isHeader) {
        labelWidget->setStyleSheet(
            "QLabel {"
            "    color: #2c3e50;"
            "    font-size: 28px;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
    } else {
        labelWidget->setStyleSheet(
            "QLabel {"
            "    color: #34495e;"
            "    font-size: 24px;"
            "    font-weight: normal;"
            "    background: transparent;"
            "}");
    }
    labelWidget->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // Value
    QLabel *valueWidget = new QLabel(value);
    if (isHeader) {
        valueWidget->setStyleSheet(
            "QLabel {"
            "    color: #e74c3c;"
            "    font-size: 28px;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
    } else {
        valueWidget->setStyleSheet(
            "QLabel {"
            "    color: #7f8c8d;"
            "    font-size: 24px;"
            "    font-weight: normal;"
            "    background: transparent;"
            "}");
    }
    valueWidget->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    itemLayout->addWidget(labelWidget, 1);
    itemLayout->addWidget(valueWidget, 1);

    infoItems[label] = itemWidget;
    valueLabels[label] = valueWidget;

    infoLayout->addWidget(itemWidget);

    // Add separator for non-header items
    if (!isHeader) {
        QWidget *separator = new QWidget();
        separator->setFixedHeight(1);
        separator->setStyleSheet(
            "QWidget {"
            "    background: #ecf0f1;"
            "    border: none;"
            "}");
        infoLayout->addWidget(separator);
    }
}

void DeviceInfoWidget::createDeviceInfo() {
    int count;
    rockchip_data_t data;
    wifi_network_info_t current_info;
    rockchip_partition_info_t info[4];

    createInfoItem("Device Name", DEVICE_NAME, true);
    createInfoItem("App Version", VERSION);

    rockchip_get_system_info(&data);
    createInfoItem("RAM", QString::asprintf("%.1lf", data.mem_total / (1024.0 * 1024.0)) + "GB DDR4");
    createInfoItem("RAM Usage", QString::asprintf("%.1lf", data.mem_used / (1024.0 * 1024.0)) + "GB");

    rockchip_get_storage_info(info, &count);
    for (int i = 0; i < count; i++) {
        QString value = QString::fromUtf8(info[i].used) + " / " + QString::fromUtf8(info[i].size);
        if (strcmp(info[i].mount_point, "/") == 0) {
            createInfoItem("Storage System", value);
        } else if (strcmp(info[i].mount_point, "/oem") == 0) {
            createInfoItem("Storage OEM", value);
        } else if (strcmp(info[i].mount_point, "/userdata") == 0) {
            createInfoItem("Storage Userdata", value);
        }
    }

    createInfoItem("CPU temperature", QString::asprintf("%.2f", data.cpu_temp) + "℃");
    createInfoItem("GPU temperature", QString::asprintf("%.2f", data.gpu_temp) + "℃");

    wifi_get_current_network_info(&current_info);
    createInfoItem("MAC Address", QString::fromUtf8(current_info.mac_address));
    createInfoItem("IPv4 Address", QString::fromUtf8(current_info.ip_address));
    createInfoItem("WiFi RSSI", QString::number(current_info.rssi) + "dB");

    createInfoItem("Uptime", QString::fromUtf8(data.uptime_str));
}

void DeviceInfoWidget::onBackClicked() {
    emit backRequested();
}
