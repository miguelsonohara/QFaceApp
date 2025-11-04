#include "wlanwidget.h"

#include <rknn_face/wifi_setting.h>

#include <QDebug>
#include <QIcon>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>
#include <QTimer>

#include "module/switch/switch.h"

WLANWidget::WLANWidget(int screenWidth, int screenHeight, QWidget *parent) : QWidget(parent),
                                                                             screenWidth(screenWidth),
                                                                             screenHeight(screenHeight),
                                                                             connectedSSID(""),
                                                                             connectedFrequency(""),
                                                                             connectedSignalStrength(0),
                                                                             connectedWidget(nullptr),
                                                                             wlanToggleBtn(nullptr),
                                                                             connectionTimeout(0) {
    connectionTimer = new QTimer(this);
    connectionTimer->setSingleShot(true);
    connect(connectionTimer, &QTimer::timeout, this, &WLANWidget::checkConnectionStatus);
    initUI();
}

WLANWidget::~WLANWidget() {
}

void WLANWidget::initUI() {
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
    connect(backBtn, &QPushButton::clicked, this, &WLANWidget::onBackClicked);

    // Title label
    titleLabel = new QLabel(tr("WLAN"), headerWidget);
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
    scrollArea = new QScrollArea(this);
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

    scrollContent = new QWidget();
    scrollContent->setStyleSheet(
        "QWidget {"
        "    background: #f5f5f5;"
        "    border: none;"
        "}");

    mainLayout = new QVBoxLayout(scrollContent);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(8);

    createWLANSection();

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

    updateCurrentNetwork();
}

void WLANWidget::setConnectedWifi(const QString &ssid, const QString &frequency, int signalStrength) {
    connectedSSID = ssid;
    connectedFrequency = frequency;
    connectedSignalStrength = signalStrength;
    updateConnectedWifiDisplay();
}

void WLANWidget::updateConnectedWifiDisplay() {
    if (!connectedWidget) {
        return;
    }

    if (connectedSSID.isEmpty()) {
        connectedWidget->setVisible(false);
    } else {
        connectedWidget->setVisible(true);

        // Update the labels in connected widget
        QLabel *ssidLabel = connectedWidget->findChild<QLabel *>("ssidLabel");
        QLabel *frequencyLabel = connectedWidget->findChild<QLabel *>("frequencyLabel");
        QLabel *wifiIcon = connectedWidget->findChild<QLabel *>("wifiIcon");
        QLabel *arrowIcon = connectedWidget->findChild<QLabel *>("arrowIcon");

        if (ssidLabel) {
            ssidLabel->setText(connectedSSID);
        }
        if (arrowIcon) {
            arrowIcon->setVisible(false);
        }
        if (frequencyLabel) {
            if (connectedFrequency == "Connecting...") {
                frequencyLabel->setText("Connecting...");
                frequencyLabel->setStyleSheet(
                    "QLabel {"
                    "    color: #ff9500;"
                    "    font-size: 18px;"
                    "    font-weight: normal;"
                    "    font-weight: bold;"
                    "    background: transparent;"
                    "}");
            } else if (connectedFrequency == "Connection failed") {
                frequencyLabel->setText("Connection failed");
                frequencyLabel->setStyleSheet(
                    "QLabel {"
                    "    color: #ff3b30;"
                    "    font-size: 18px;"
                    "    font-weight: normal;"
                    "    font-weight: bold;"
                    "    background: transparent;"
                    "}");
            } else {
                frequencyLabel->setText(connectedFrequency);
                frequencyLabel->setStyleSheet(
                    "QLabel {"
                    "    color: #007aff;"
                    "    font-size: 18px;"
                    "    font-weight: normal;"
                    "    font-weight: bold;"
                    "    background: transparent;"
                    "}");
                if (arrowIcon) {
                    arrowIcon->setVisible(true);
                }
            }
        }

        if (wifiIcon) {
            QString iconPath = getIconWifiSignal(connectedSignalStrength);
            QPixmap wifiPixmap(iconPath);
            int iconSize = screenWidth / 20;
            if (!wifiPixmap.isNull()) {
                wifiIcon->setPixmap(wifiPixmap.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
        }
    }
}

void WLANWidget::createWLANSection() {
    int itemHeight = screenWidth / 8;
    int padding = screenWidth / 40;
    bool wifiEnable = (wifi_get_status() == 0) ? false : true;

    // WLAN Toggle Section
    QWidget *toggleWidget = new QWidget();
    toggleWidget->setFixedHeight(itemHeight);
    toggleWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QHBoxLayout *toggleLayout = new QHBoxLayout(toggleWidget);
    toggleLayout->setContentsMargins(padding * 2, 0, padding * 2, 0);
    toggleLayout->setSpacing(15);

    // WLAN Text
    QLabel *wlanLabel = new QLabel("WLAN");
    wlanLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");
    wlanLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    wlanToggleBtn = new Switch(QBrush("#ff3232"), this);
    wlanToggleBtn->setFixedSize(screenWidth / 8, screenWidth / 15);
    wlanToggleBtn->setSwitchHeight(screenWidth / 15);
    wlanToggleBtn->setChecked(wifiEnable);
    wlanToggleBtn->setEnabled(!wlanToggleBtn->isChecked());

    connect(wlanToggleBtn, &Switch::toggled, this, &WLANWidget::onToggleClicked);

    toggleLayout->addWidget(wlanLabel);
    toggleLayout->addStretch(1);
    toggleLayout->addWidget(wlanToggleBtn);

    mainLayout->addWidget(toggleWidget);

    // Add separator
    QWidget *separator1 = new QWidget();
    separator1->setFixedHeight(1);
    separator1->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator1);

    // Connected Network Section - using createWLANItem
    connectedWidget = createWLANItem("VP-BOM 5G", "Connected", -65, true);
    mainLayout->addWidget(connectedWidget);
    QWidget *spacer = new QWidget();
    spacer->setFixedSize(itemHeight * 0.2, itemHeight * 0.2);
    mainLayout->addWidget(spacer);

    // Available Networks Header
    QWidget *availableHeaderWidget = new QWidget();
    availableHeaderWidget->setFixedHeight(itemHeight);
    availableHeaderWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QHBoxLayout *availableHeaderLayout = new QHBoxLayout(availableHeaderWidget);
    availableHeaderLayout->setContentsMargins(padding * 2, 0, padding * 2, 0);

    QLabel *availableLabel = new QLabel("Available networks");
    availableLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");

    refreshBtn = new QPushButton("Refresh");
    refreshBtn->setFixedSize(screenWidth / 5, screenWidth / 14);
    refreshBtn->setStyleSheet(
        "QPushButton {"
        "    color: #ff3232;"
        "    font-size: 18px;"
        "    font-weight: normal;"
        "    background: transparent;"
        "    border: 1px solid #ff3232;"
        "    border-radius: 6px;"
        "    padding: 4px 12px;"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(0, 122, 255, 0.1);"
        "}");

    connect(refreshBtn, &QPushButton::clicked, this, &WLANWidget::onRefreshClicked);
    refreshBtn->setVisible(false);

    scanning = new QLabel("Scanning ...");
    scanning->setStyleSheet(
        "QLabel {"
        "    color: #ff3232;"
        "    font-size: 18px;"
        "    font-weight: normal;"
        "    background: transparent;"
        "}");
    wlanLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    scanning->setVisible(false);
    availableHeaderLayout->addWidget(availableLabel);
    availableHeaderLayout->addStretch(1);
    availableHeaderLayout->addWidget(refreshBtn);
    availableHeaderLayout->addWidget(scanning);

    mainLayout->addWidget(availableHeaderWidget);

    // Add separator
    QWidget *separator2 = new QWidget();
    separator2->setFixedHeight(1);
    separator2->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator2);

    // Available Networks List
    availableNetworksContainer = new QWidget();
    availableNetworksContainer->setStyleSheet(
        "QWidget {"
        "    background: #f5f5f5;"
        "    border: none;"
        "}");
    QVBoxLayout *availableLayout = new QVBoxLayout(availableNetworksContainer);
    availableLayout->setContentsMargins(0, 0, 0, 0);
    availableLayout->setSpacing(0);

    mainLayout->addWidget(availableNetworksContainer);
    if (wifiEnable) {
        startScan();
    }
}

QWidget *WLANWidget::createWLANItem(const QString &ssid, const QString &frequency, int signalStrength, bool isConnected) {
    int itemHeight = screenWidth / 7;
    int padding = screenWidth / 40;
    int iconSize = screenWidth / 20;

    QWidget *itemWidget = new QWidget();

    itemWidget->setFixedHeight(itemHeight);
    if (!isConnected) {
        itemWidget->setProperty("isNetworkItem", true);
        itemWidget->setCursor(Qt::PointingHandCursor);
        itemWidget->installEventFilter(this);
    }
    itemWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    itemWidget->setProperty("ssid", ssid);

    QHBoxLayout *itemLayout = new QHBoxLayout(itemWidget);
    itemLayout->setContentsMargins(padding * 2 + 16, 10, padding * 2 + 16, 10);
    itemLayout->setSpacing(12);

    // WiFi Icon
    QLabel *wifiIcon = new QLabel();
    wifiIcon->setObjectName("wifiIcon");
    wifiIcon->setFixedSize(iconSize, iconSize);
    wifiIcon->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "}");
    // Set WiFi icon image
    QPixmap wifiPixmap(getIconWifiSignal(signalStrength));
    if (!wifiPixmap.isNull()) {
        wifiIcon->setPixmap(wifiPixmap.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    // Network Info
    QWidget *infoWidget = new QWidget();
    QVBoxLayout *infoLayout = new QVBoxLayout(infoWidget);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(2);

    // SSID
    QLabel *ssidLabel = new QLabel(ssid);
    ssidLabel->setObjectName("ssidLabel");
    if (isConnected) {
        ssidLabel->setStyleSheet(
            "QLabel {"
            "    color: #000000;"
            "    font-size: 26px;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
    } else {
        ssidLabel->setStyleSheet(
            "QLabel {"
            "    color: #000000;"
            "    font-size: 22px;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
    }

    // Frequency
    QLabel *frequencyLabel = new QLabel(frequency);
    frequencyLabel->setObjectName("frequencyLabel");
    if (isConnected) {
        frequencyLabel->setStyleSheet(
            "QLabel {"
            "    color: #007aff;"
            "    font-size: 18px;"
            "    font-weight: normal;"
            "    font-weight: bold;"
            "    background: transparent;"
            "}");
    } else {
        frequencyLabel->setStyleSheet(
            "QLabel {"
            "    color: #8e8e93;"
            "    font-size: 18px;"
            "    font-weight: normal;"
            "    background: transparent;"
            "}");
    }

    infoLayout->addWidget(ssidLabel);
    infoLayout->addWidget(frequencyLabel);

    // Arrow Icon
    QLabel *arrowIcon = new QLabel();
    arrowIcon->setObjectName("arrowIcon");
    arrowIcon->setFixedSize(iconSize, iconSize);
    arrowIcon->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "}");
    // Set arrow icon image
    QString iconPath;
    if (isConnected) {
        iconPath = ":/images/icon_tick.png";
    } else {
        iconPath = ":/images/icon_arrow_right.png";
    }
    QPixmap arrowPixmap(iconPath);
    if (!arrowPixmap.isNull()) {
        arrowIcon->setPixmap(arrowPixmap.scaled(arrowIcon->size(),
                                                Qt::KeepAspectRatio,
                                                Qt::SmoothTransformation));
    }

    QWidget *spacer = new QWidget();
    spacer->setFixedSize(padding, padding);

    itemLayout->addWidget(wifiIcon);
    itemLayout->addWidget(spacer);
    itemLayout->addWidget(infoWidget);
    itemLayout->addStretch(1);
    itemLayout->addWidget(arrowIcon);

    if (!isConnected) {
        wlanItems[ssid] = itemWidget;
        // mainLayout->addWidget(itemWidget);
        QVBoxLayout *availableLayout = qobject_cast<QVBoxLayout *>(availableNetworksContainer->layout());
        if (availableLayout) {
            availableLayout->addWidget(itemWidget);
        }

        // Add separator for non-connected items
        QWidget *separator = new QWidget();
        separator->setFixedHeight(1);
        separator->setStyleSheet(
            "QWidget {"
            "    background: #e0e0e0;"
            "    border: none;"
            "}");
        separator->setProperty("isNetworkSeparator", true);
        // mainLayout->addWidget(separator);
        if (availableLayout) {
            availableLayout->addWidget(separator);
        }
    }

    return itemWidget;
}

QString WLANWidget::getIconWifiSignal(int rssi) {
    QString icon;
    if (rssi >= -50) {
        icon = ":/images/icon_wifi_signal_4.png";
    } else if (rssi >= -70) {
        icon = ":/images/icon_wifi_signal_3.png";
    } else if (rssi >= -85) {
        icon = ":/images/icon_wifi_signal_2.png";
    } else {
        icon = ":/images/icon_wifi_signal_1.png";
    }
    return icon;
}

void WLANWidget::updateCurrentNetwork() {
    wifi_network_info_t network;
    int ret = wifi_get_current_network_info(&network);
    if (ret < 0) {
        return;
    }
    setConnectedWifi(QString::fromUtf8(network.ssid), "Connected", network.rssi);
}

void WLANWidget::clearAvailableNetworks() {
    QVBoxLayout *availableLayout = qobject_cast<QVBoxLayout *>(availableNetworksContainer->layout());
    if (!availableLayout) {
        return;
    }

    QList<QWidget *> widgetsToRemove;
    for (int i = 0; i < availableLayout->count(); ++i) {
        QLayoutItem *item = availableLayout->itemAt(i);
        if (item && item->widget()) {
            QWidget *widget = item->widget();
            if (widget->property("isNetworkItem").toBool() ||
                widget->property("isNetworkSeparator").toBool()) {
                widgetsToRemove.append(widget);
            }
        }
    }
    foreach (QWidget *widget, widgetsToRemove) {
        availableLayout->removeWidget(widget);
        if (widget->property("isNetworkItem").toBool()) {
            QString ssid = widget->property("ssid").toString();
            wlanItems.remove(ssid);
        }
        widget->deleteLater();
    }
}

void WLANWidget::startScan(int delay) {
    clearAvailableNetworks();
    refreshBtn->setVisible(false);
    scanning->setVisible(true);
    QTimer::singleShot(delay, this, [this]() {
        QString ssid;
        wifi_network_info_t networks[21];
        int count = wifi_scan_networks(networks, sizeof(networks) - 1);
        for (int i = 0; i < count; i++) {
            ssid = QString::fromUtf8(networks[i].ssid, 64).trimmed();
            ssid = ssid.left(ssid.indexOf(QChar('\0')));
            if (!ssid.isEmpty()) {
                createWLANItem(ssid,
                               (networks[i].frequency > 5000) ? "5G" : "2.4G",
                               networks[i].rssi);
            }
        }
        scanning->setVisible(false);
        wlanToggleBtn->setEnabled(true);
        if (!connectionTimer->isActive()) {
            refreshBtn->setVisible(true);
        }
    });
}

void WLANWidget::checkConnectionStatus() {
    wifi_network_info_t network;
    QString currentSSID;
    if (wifi_get_current_network_info(&network) >= 0) {
        currentSSID = QString::fromUtf8(network.ssid);

        if (!currentSSID.isEmpty()) {
            setConnectedWifi(currentSSID, "Connecting...", 0);
            if (strlen(network.ip_address) > 0 &&
                (strcmp(network.ip_address, "169.254.204.223") != 0 ||
                 strcmp(network.ip_address, "0.0.0.0") != 0)) {
                setConnectedWifi(currentSSID, "Connected", network.rssi);
                refreshBtn->setVisible(true);
                connectionTimer->stop();
                connectionTimeout = 0;
                return;
            }
        }
    }
    connectionTimeout += 1000;

    if (connectionTimeout >= 20000) {
        setConnectedWifi(currentSSID, "Connection failed", 0);
        refreshBtn->setVisible(true);
        connectionTimer->stop();
        connectionTimeout = 0;
    } else {
        connectionTimer->start(1000);
    }
}

void WLANWidget::onBackClicked() {
    if (connectionTimer->isActive()) {
        connectionTimer->stop();
    }
    emit backRequested();
}

void WLANWidget::onToggleClicked(bool checked) {
    if (checked) {
        wlanToggleBtn->setEnabled(false);
        QTimer::singleShot(500, this, [this]() {
            if (wifi_turn_on() < 0) {
                refreshBtn->setVisible(false);
            }
            connectionTimer->start(1000);
            startScan(0);
        });
    } else {
        if (connectionTimer->isActive()) {
            connectionTimer->stop();
        }

        if (wifi_turn_off() < 0) {
            refreshBtn->setVisible(true);
            return;
        }
        setConnectedWifi("", "");
        clearAvailableNetworks();
        refreshBtn->setVisible(false);
    }
}

void WLANWidget::onRefreshClicked() {
    if (connectionTimer->isActive()) {
        connectionTimer->stop();
    }
    startScan();
}

void WLANWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        mousePoint = event->globalPos();
        event->accept();
    }
}

void WLANWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (mousePoint == event->globalPos()) {
        QWidget *child = childAt(event->pos());
        if (child) {
            QWidget *itemWidget = findItemWidget(child);
            if (itemWidget) {
                QString ssid = itemWidget->property("ssid").toString();
                if (!ssid.isEmpty()) {
                    if (ssid != connectedSSID) {
                        emit handleItemRequested(ssid);
                    }
                    event->accept();
                }
            }
        }
    }
}

QWidget *WLANWidget::findItemWidget(QWidget *child) {
    while (child && child != this) {
        if (!child->property("isNetworkItem").isNull()) {
            return child;
        }
        child = child->parentWidget();
    }
    return nullptr;
}

void WLANWidget::connectWifi(const QString &ssid, const QString &password) {
    if (wifi_configure_network(ssid.toUtf8().constData(), password.toUtf8().constData()) < 0) {
        return;
    }
    setConnectedWifi(ssid, "Connecting...", 0);
    if (connectionTimer->isActive()) {
        connectionTimer->stop();
    }
    connectionTimer->start(1000);
}
