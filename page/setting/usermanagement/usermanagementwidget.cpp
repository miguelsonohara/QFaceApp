#include "usermanagementwidget.h"

#include <rknn_face/face_control.h>

#include <QBitmap>
#include <QDebug>
#include <QIcon>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>

#include "module/keyboard/qtkeyboard.h"

UserManagementWidget::UserManagementWidget(int screenWidth, int screenHeight, QWidget *parent)
    : QWidget(parent),
      keyBoard(nullptr),
      screenWidth(screenWidth),
      screenHeight(screenHeight),
      currentPage(1),
      usersPerPage(20) {
    initUI();
}

UserManagementWidget::~UserManagementWidget() {
}

void UserManagementWidget::initUI() {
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
    connect(backBtn, &QPushButton::clicked, this, &UserManagementWidget::onBackClicked);

    // Title label
    titleLabel = new QLabel(tr("User Management"), headerWidget);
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

    createUserListSection();

    // mainLayout->addStretch(1);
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

    // Load all user data first
    allEmails = getListEmployeeEmail();
    allNames = getListEmployeeName();
    allIds = getListEmployeeId();

    totalUsers = allNames.size();
    totalPages = (totalUsers + usersPerPage - 1) / usersPerPage;

    isSearching = false;
    currentSearchText = "";

    // Load first page
    loadUsers(1);
}

void UserManagementWidget::createUserListSection() {
    int itemHeight = screenWidth / 8;
    int padding = screenWidth / 40;
    int editSize = screenWidth / 10;

    // Search Section
    QWidget *searchWidget = new QWidget();
    searchWidget->setFixedHeight(itemHeight * 1.8);
    searchWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *searchLayout = new QVBoxLayout(searchWidget);
    searchLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    searchLayout->setSpacing(10);

    QLabel *searchTitleLabel = new QLabel("Search User");
    searchTitleLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");

    searchEdit = new QLineEdit();
    searchEdit->setFixedHeight(editSize);
    searchEdit->setPlaceholderText(tr("Enter user name to search..."));
    searchEdit->setFont(QFont("Ubuntu", 12));
    searchEdit->setMaxLength(50);
    searchEdit->setStyleSheet(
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
    searchEdit->installEventFilter(this);
    connect(searchEdit, &QLineEdit::textChanged, this, &UserManagementWidget::onSearchTextChanged);

    searchLayout->addWidget(searchTitleLabel);
    searchLayout->addWidget(searchEdit);

    mainLayout->addWidget(searchWidget);

    // Add separator
    QWidget *separator = new QWidget();
    separator->setFixedHeight(1);
    separator->setStyleSheet(
        "QWidget {"
        "    background: #e0e0e0;"
        "    border: none;"
        "}");
    mainLayout->addWidget(separator);

    // Users List Section
    QWidget *usersWidget = new QWidget();
    usersWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    usersLayout = new QVBoxLayout(usersWidget);
    usersLayout->setContentsMargins(0, 0, 0, 0);
    usersLayout->setSpacing(2);

    usersContent = new QWidget();
    usersContent->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "}");

    QVBoxLayout *usersContentLayout = new QVBoxLayout(usersContent);
    usersContentLayout->setContentsMargins(0, 0, 0, 0);
    usersContentLayout->setSpacing(2);

    usersLayout->addWidget(usersContent);

    mainLayout->addWidget(usersWidget);
    mainLayout->addStretch(1);

    // Pagination Section
    paginationWidget = new QWidget();
    paginationWidget->setFixedHeight(itemHeight * 1.2);
    paginationWidget->setStyleSheet(
        "QWidget {"
        "    background: #ffffff;"
        "    border: none;"
        "    border-top: 1px solid #e0e0e0;"
        "}");

    QHBoxLayout *paginationLayout = new QHBoxLayout(paginationWidget);
    paginationLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    paginationLayout->setSpacing(15);

    // Previous page button
    prevPageBtn = new QPushButton("Previous");
    prevPageBtn->setFixedHeight(editSize * 0.8);
    prevPageBtn->setStyleSheet(
        "QPushButton {"
        "    background: rgba(253, 37, 37, 1);"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-weight: bold;"
        "    font-size: 20px;"
        "    min-width: 120px;"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(211, 38, 38, 1);"
        "}"
        "QPushButton:disabled {"
        "    background: rgba(211, 38, 38, 0.2);"
        "    color: rgba(255, 255, 255, 1);"
        "}");
    connect(prevPageBtn, &QPushButton::clicked, this, &UserManagementWidget::onPrevPageClicked);

    // Page info label
    pageInfoLabel = new QLabel();
    pageInfoLabel->setStyleSheet(
        "QLabel {"
        "    color: #000000;"
        "    font-size: 20px;"
        "    font-weight: bold;"
        "    border: none;"
        "    background: transparent;"
        "}");
    pageInfoLabel->setAlignment(Qt::AlignCenter);

    // Next page button
    nextPageBtn = new QPushButton("Next");
    nextPageBtn->setFixedHeight(editSize * 0.8);
    nextPageBtn->setStyleSheet(
        "QPushButton {"
        "    background: rgba(253, 37, 37, 1);"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-weight: bold;"
        "    font-size: 20px;"
        "    min-width: 120px;"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(211, 38, 38, 1);"
        "}"
        "QPushButton:disabled {"
        "    background: rgba(211, 38, 38, 0.2);"
        "    color: rgba(255, 255, 255, 1);"
        "}");
    connect(nextPageBtn, &QPushButton::clicked, this, &UserManagementWidget::onNextPageClicked);

    paginationLayout->addWidget(prevPageBtn);
    paginationLayout->addWidget(pageInfoLabel, 1);
    paginationLayout->addWidget(nextPageBtn);

    mainLayout->addWidget(paginationWidget);

    // Update pagination info
    updatePaginationInfo();
}

void UserManagementWidget::createUserItem(const QString &userName, const QString &email, const QString &avatarPath) {
    int itemHeight = screenWidth / 7;
    int avatarSize = screenWidth / 10;
    int padding = screenWidth / 40;

    QWidget *userWidget = new QWidget();
    userWidget->setFixedHeight(itemHeight);
    userWidget->setProperty("userName", userName);
    userWidget->setCursor(Qt::PointingHandCursor);

    userWidget->setStyleSheet(
        "QWidget {"
        "    background: white;"
        "    border: none;"
        "    margin: 0px;"
        "    padding: 0px;"
        "}"
        "QWidget[selected=\"true\"] {"
        "    background: rgba(252, 238, 238, 1);"
        "}");

    QHBoxLayout *userLayout = new QHBoxLayout(userWidget);
    userLayout->setContentsMargins(padding * 2, padding, padding * 2, padding);
    userLayout->setSpacing(15);

    // Avatar
    QLabel *avatarLabel = new QLabel();
    avatarLabel->setFixedSize(avatarSize, avatarSize);
    avatarLabel->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: " +
        QString::number(avatarSize / 2) +
        "px;"
        "}");

    QPixmap pixmap;
    if (QFile::exists(avatarPath)) {
        pixmap.load(avatarPath);
        if (pixmap.isNull()) {
            pixmap.load(":/images/default_user_face.png");
        }
    } else {
        pixmap.load(":/images/default_user_face.png");
    }

    if (!pixmap.isNull()) {
        QPixmap cachedPixmap = createRoundedPixmap(pixmap, avatarSize);
        if (!cachedPixmap.isNull()) {
            avatarLabel->setPixmap(cachedPixmap);
        }
    }

    // User info
    QWidget *infoWidget = new QWidget();
    infoWidget->setStyleSheet(
        "QWidget {"
        "    background: transparent;"
        "    border: none;"
        "}");
    QVBoxLayout *infoLayout = new QVBoxLayout(infoWidget);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(5);

    // Name label - Bold style
    QLabel *nameLabel = new QLabel(userName);
    nameLabel->setStyleSheet(
        "QLabel {"
        "    color: black;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");
    nameLabel->setAlignment(Qt::AlignVCenter);

    // Email label - Normal style
    QLabel *emailLabel = new QLabel(email);
    emailLabel->setStyleSheet(
        "QLabel {"
        "    color: #666666;"
        "    font-size: 20px;"
        "    font-weight: normal;"
        "    background: transparent;"
        "}");
    emailLabel->setAlignment(Qt::AlignVCenter);

    infoLayout->addWidget(nameLabel);
    infoLayout->addWidget(emailLabel);

    userLayout->addWidget(avatarLabel);
    userLayout->addWidget(infoWidget, 1);  // Info takes remaining space

    userLayout->setAlignment(Qt::AlignVCenter);

    userItems[userName] = userWidget;

    QVBoxLayout *contentLayout = qobject_cast<QVBoxLayout *>(usersContent->layout());
    if (contentLayout) {
        contentLayout->addWidget(userWidget);
    }
}

void UserManagementWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        mousePoint = event->globalPos();
        event->accept();
    }
}

void UserManagementWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (mousePoint == event->globalPos()) {
        QWidget *child = childAt(event->pos());
        if (child) {
            QWidget *userWidget = findUserWidget(child);
            if (userWidget) {
                QString userName = getUserNameFromWidget(userWidget);
                if (!userName.isEmpty()) {
                    onUserClicked(userName);
                }
            }
        }
    }
}

void UserManagementWidget::onUserClicked(const QString &userName) {
    if (!selectedUser.isEmpty() && userItems.contains(selectedUser)) {
        QWidget *prevWidget = userItems[selectedUser];
        prevWidget->setProperty("selected", false);
        prevWidget->setStyleSheet(prevWidget->styleSheet());
    }

    selectedUser = userName;
    if (userItems.contains(userName)) {
        QWidget *currentWidget = userItems[userName];
        currentWidget->setProperty("selected", true);
        currentWidget->setStyleSheet(currentWidget->styleSheet());
    }

    qDebug() << "User selected:" << userName;
}

QString UserManagementWidget::getUserNameFromWidget(QWidget *widget) {
    return widget->property("userName").toString();
}

QWidget *UserManagementWidget::findUserWidget(QWidget *child) {
    while (child && child != this) {
        if (!child->property("userName").isNull()) {
            return child;
        }
        child = child->parentWidget();
    }
    return nullptr;
}

void UserManagementWidget::onBackClicked() {
    if (keyBoard) {
        keyBoard->hidePanel();
    }
    emit backRequested();
}

void UserManagementWidget::onNextPageClicked() {
    if (currentPage < totalPages) {
        loadUsers(currentPage + 1);
    }
}

void UserManagementWidget::onPrevPageClicked() {
    if (currentPage > 1) {
        loadUsers(currentPage - 1);
    }
}

void UserManagementWidget::onSearchTextChanged(const QString &text) {
    currentSearchText = text.trimmed();

    if (currentSearchText.isEmpty()) {
        // Reset to normal pagination
        isSearching = false;
        filteredIndices.clear();
        totalUsers = allNames.size();
        totalPages = (totalUsers + usersPerPage - 1) / usersPerPage;
        loadUsers(1);
    } else {
        // Perform search with pagination
        performSearch(currentSearchText);
    }
}

void UserManagementWidget::performSearch(const QString &filterText) {
    isSearching = true;

    // Get filtered user indices
    filteredIndices = getFilteredUserIndices(filterText);
    totalUsers = filteredIndices.size();
    totalPages = (totalUsers + usersPerPage - 1) / usersPerPage;

    // Load first page of search results
    if (totalPages > 0) {
        loadUsers(1);
    } else {
        // No results found
        clearUserList();
        showNoUsersMessage();
        updatePaginationInfo();
    }
}

std::vector<int> UserManagementWidget::getFilteredUserIndices(const QString &filterText) {
    std::vector<int> indices;

    for (size_t i = 0; i < allNames.size(); ++i) {
        QString userName = QString::fromStdString(allNames[i]);
        QString email = (i < allEmails.size()) ? QString::fromStdString(allEmails[i]) : "";

        // Check if name or email contains the filter text (case insensitive)
        if (userName.contains(filterText, Qt::CaseInsensitive) ||
            email.contains(filterText, Qt::CaseInsensitive)) {
            indices.push_back(i);
        }
    }

    return indices;
}

void UserManagementWidget::clearUserList() {
    // Clear all user items
    QVBoxLayout *contentLayout = qobject_cast<QVBoxLayout *>(usersContent->layout());
    if (contentLayout) {
        QLayoutItem *item;
        while ((item = contentLayout->takeAt(0)) != nullptr) {
            if (item->widget()) {
                item->widget()->deleteLater();
            }
            delete item;
        }
    }
    userItems.clear();
    selectedUser.clear();
}

void UserManagementWidget::showNoUsersMessage() {
    QWidget *noUsersWidget = new QWidget();
    noUsersWidget->setFixedHeight(screenWidth / 6);
    noUsersWidget->setStyleSheet(
        "QWidget {"
        "    background: white;"
        "    border: none;"
        "}");

    QHBoxLayout *noUsersLayout = new QHBoxLayout(noUsersWidget);
    noUsersLayout->setContentsMargins(20, 0, 20, 0);

    QString message;
    if (isSearching && !currentSearchText.isEmpty()) {
        message = QString("No users found for \"%1\"").arg(currentSearchText);
    } else {
        message = "No users found";
    }

    QLabel *noUsersLabel = new QLabel(message);
    noUsersLabel->setStyleSheet(
        "QLabel {"
        "    color: #666666;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}");
    noUsersLabel->setAlignment(Qt::AlignCenter);

    noUsersLayout->addWidget(noUsersLabel);

    QVBoxLayout *contentLayout = qobject_cast<QVBoxLayout *>(usersContent->layout());
    if (contentLayout) {
        contentLayout->addWidget(noUsersWidget);
    }
}

void UserManagementWidget::updatePaginationInfo() {
    QString pageInfo;

    if (isSearching && !currentSearchText.isEmpty()) {
        if (totalUsers == 0) {
            pageInfo = QString("No results for \"%1\"").arg(currentSearchText);
        } else {
            pageInfo = QString("Page %1 of %2 - %3 results for \"%4\"")
                           .arg(currentPage)
                           .arg(totalPages)
                           .arg(totalUsers)
                           .arg(currentSearchText);
        }
    } else {
        if (totalUsers == 0) {
            pageInfo = "No users found";
        } else {
            pageInfo = QString("Page %1 of %2 - Total %3 users")
                           .arg(currentPage)
                           .arg(totalPages)
                           .arg(totalUsers);
        }
    }

    pageInfoLabel->setText(pageInfo);

    // Update button states
    prevPageBtn->setEnabled(currentPage > 1);
    nextPageBtn->setEnabled(currentPage < totalPages);

    // Hide pagination if no users or only one page
    paginationWidget->setVisible(totalUsers > 0 && totalPages > 1);
}

void UserManagementWidget::loadUsers(int page) {
    if (page < 1)
        page = 1;
    if (totalPages > 0 && page > totalPages)
        page = totalPages;

    currentPage = page;

    // Clear current user list
    clearUserList();

    if (totalUsers == 0) {
        showNoUsersMessage();
        updatePaginationInfo();
        return;
    }

    // Calculate start and end index for current page
    int startIndex = (page - 1) * usersPerPage;
    int endIndex = qMin(startIndex + usersPerPage, totalUsers);

    qDebug() << "Loading page" << page << "Users" << startIndex << "to" << endIndex - 1
             << "(Searching:" << isSearching << "Filter:" << currentSearchText << ")";

    if (isSearching) {
        // Load filtered users for current page
        for (int i = startIndex; i < endIndex; ++i) {
            int originalIndex = filteredIndices[i];
            loadSingleUser(originalIndex);
        }
    } else {
        // Load all users for current page
        for (int i = startIndex; i < endIndex; ++i) {
            loadSingleUser(i);
        }
    }

    // Update pagination controls
    updatePaginationInfo();
}

void UserManagementWidget::loadSingleUser(int index) {
    if (index < 0 || index >= static_cast<int>(allNames.size())) {
        return;
    }

    QString userName = QString::fromStdString(allNames[index]);

    QString email = "";
    if (index < static_cast<int>(allEmails.size())) {
        email = QString::fromStdString(allEmails[index]);
    }

    QString imagePath = "";
    QString idStr = QString::number(allIds[index]);
    if (index < static_cast<int>(allIds.size()) && !idStr.isEmpty()) {
        imagePath = "/userdata/snapshot/" + idStr + ".jpg";

        // Check if file exists, if not use default avatar
        QFile file(imagePath);
        if (!file.exists()) {
            imagePath = ":/images/default_user_face.png";
        }
    } else {
        imagePath = ":/images/default_user_face.png";
    }

    createUserItem(userName, email, imagePath);
}

QPixmap UserManagementWidget::createRoundedPixmap(const QPixmap &source, int size) {
    if (source.isNull() || size <= 0)
        return QPixmap();

    QPixmap scaledPixmap = source.scaled(size, size,
                                         Qt::KeepAspectRatioByExpanding,
                                         Qt::SmoothTransformation);

    QPixmap resultPixmap(size, size);
    resultPixmap.fill(Qt::transparent);

    QPainter painter(&resultPixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    QPainterPath path;
    path.addEllipse(0, 0, size, size);
    painter.setClipPath(path);

    painter.drawPixmap(0, 0, scaledPixmap);
    painter.end();

    return resultPixmap;
}

bool UserManagementWidget::eventFilter(QObject *obj, QEvent *e) {
    if (obj == searchEdit && e->type() == QEvent::MouseButtonPress) {
        if (keyBoard && keyBoard->isHidden()) {
            keyBoard->showPanel();
        }
        if (keyBoard) {
            keyBoard->focusLineEdit(searchEdit);
        }
    }
    return QWidget::eventFilter(obj, e);
}
