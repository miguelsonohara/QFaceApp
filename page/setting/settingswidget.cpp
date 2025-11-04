#include "settingswidget.h"

#include <QDebug>
#include <QIcon>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>

SettingsWidget::SettingsWidget(int screenWidth, int screenHeight, QWidget *parent) : QWidget(parent),
                                                                                     screenWidth(screenWidth),
                                                                                     screenHeight(screenHeight) {
    initUI();
}

SettingsWidget::~SettingsWidget() {
}

void SettingsWidget::initUI() {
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
    connect(backBtn, &QPushButton::clicked, this, &SettingsWidget::onBackClicked);

    // Title label
    titleLabel = new QLabel(tr("Settings"), headerWidget);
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
    headerLayout->addWidget(titleLabel, 0, Qt::AlignCenter);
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

    settingsLayout = new QVBoxLayout(scrollContent);
    settingsLayout->setContentsMargins(0, 0, 0, 0);
    settingsLayout->setSpacing(2);

    // Add settings items based on the example image with appropriate icons
    createSettingItem(":/images/icon_device_setting.png", "Device info");
    createSettingItem(":/images/icon_wlan_setting.png", "WLan");
    createSettingItem(":/images/icon_display_setting.png", "Display");
    createSettingItem(":/images/icon_sound_setting.png", "Sound");
    createSettingItem(":/images/icon_odoo_server_setting.png", "Odoo Server");
    createSettingItem(":/images/icon_iot_server_setting.png", "DBoard Server");
    createSettingItem(":/images/icon_security_setting.png", "Security");
    createSettingItem(":/images/icon_user_setting.png", "User Management");
    createSettingItem(":/images/icon_log_setting_setting.png", "Log");

    settingsLayout->addStretch(1);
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

void SettingsWidget::createSettingItem(const QString &iconPath, const QString &title) {
    int itemHeight = screenWidth / 7;
    int iconSize = screenWidth / 13;

    QWidget *itemWidget = new QWidget();
    itemWidget->setFixedHeight(itemHeight);
    itemWidget->setProperty("itemTitle", title);
    itemWidget->setCursor(Qt::PointingHandCursor);

    itemWidget->setStyleSheet(
        "QWidget {"
        "    background: white;"
        "    border: none;"
        "    margin: 0px;"
        "    padding: 0px;"
        "}"
        "QWidget[selected=\"true\"] {"
        "    background: rgba(252, 238, 238, 1);"
        "}");

    QHBoxLayout *itemLayout = new QHBoxLayout(itemWidget);
    itemLayout->setContentsMargins(20, 0, 20, 0);
    itemLayout->setSpacing(15);

    // Icon
    QLabel *iconLabel = new QLabel();
    iconLabel->setFixedSize(iconSize, iconSize);
    iconLabel->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "}");

    QPixmap pixmap(iconPath);
    if (!pixmap.isNull()) {
        iconLabel->setPixmap(pixmap.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        // Placeholder if icon not found
        iconLabel->setStyleSheet(
            "QLabel {"
            "    background: rgba(200, 200, 200, 0.5);"
            "    border-radius: 5px;"
            "}");
    }

    // Title label - Bold style
    QLabel *titleLabel = new QLabel(title);
    titleLabel->setStyleSheet(
        "QLabel {"
        "    color: black;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");
    titleLabel->setAlignment(Qt::AlignVCenter);

    // Arrow icon on the right
    QLabel *arrowLabel = new QLabel();
    arrowLabel->setFixedSize(iconSize * 0.6, iconSize * 0.6);
    arrowLabel->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "}");

    QPixmap arrowPixmap(":/images/icon_arrow_right.png");
    if (!arrowPixmap.isNull()) {
        arrowLabel->setPixmap(arrowPixmap.scaled(arrowLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    itemLayout->addWidget(iconLabel);
    itemLayout->addWidget(titleLabel, 1);  // Title takes remaining space
    itemLayout->addWidget(arrowLabel);

    itemLayout->setAlignment(Qt::AlignVCenter);

    settingItems[title] = itemWidget;

    settingsLayout->addWidget(itemWidget);
}

void SettingsWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        mousePoint = event->globalPos();
        event->accept();
    }
}

void SettingsWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (mousePoint == event->globalPos()) {
        QWidget *child = childAt(event->pos());
        if (child) {
            QWidget *itemWidget = findItemWidget(child);
            if (itemWidget) {
                QString title = getItemTitleFromWidget(itemWidget);
                if (!title.isEmpty()) {
                    onItemClicked(title);
                }
            }
        }
    }
}

void SettingsWidget::onItemClicked(const QString &itemTitle) {
    if (!selectedItem.isEmpty() && settingItems.contains(selectedItem)) {
        QWidget *prevWidget = settingItems[selectedItem];
        prevWidget->setProperty("selected", false);
        prevWidget->setStyleSheet(prevWidget->styleSheet());
    }

    selectedItem = itemTitle;
    if (settingItems.contains(itemTitle)) {
        QWidget *currentWidget = settingItems[itemTitle];
        currentWidget->setProperty("selected", true);
        currentWidget->setStyleSheet(currentWidget->styleSheet());
    }
    emit handleItemRequested(itemTitle);
}

QString SettingsWidget::getItemTitleFromWidget(QWidget *widget) {
    return widget->property("itemTitle").toString();
}

QWidget *SettingsWidget::findItemWidget(QWidget *child) {
    while (child && child != this) {
        if (!child->property("itemTitle").isNull()) {
            return child;
        }
        child = child->parentWidget();
    }
    return nullptr;
}

void SettingsWidget::onBackClicked() {
    emit backRequested();
}
