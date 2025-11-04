#ifndef USERMANAGEMENTWIDGET_H
#define USERMANAGEMENTWIDGET_H

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <string>
#include <vector>

class QKeyBoard;

class UserManagementWidget : public QWidget {
    Q_OBJECT

   public:
    explicit UserManagementWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~UserManagementWidget();

    void setKeyboard(QKeyBoard *keyboard) { this->keyBoard = keyboard; }

   signals:
    void backRequested();

   private slots:
    void onBackClicked();
    void onSearchTextChanged(const QString &text);
    void onNextPageClicked();
    void onPrevPageClicked();

   protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *e) override;

   private:
    void initUI();
    void createUserListSection();
    void createUserItem(const QString &userName, const QString &email, const QString &avatarPath);
    void onUserClicked(const QString &userName);
    QString getUserNameFromWidget(QWidget *widget);
    QWidget *findUserWidget(QWidget *child);
    void performSearch(const QString &filterText);
    void loadUsers(int page);
    void updatePaginationInfo();
    void clearUserList();
    void showNoUsersMessage();
    void loadSingleUser(int index);
    std::vector<int> getFilteredUserIndices(const QString &filterText);
    QPixmap createRoundedPixmap(const QPixmap &source, int size);

    QKeyBoard *keyBoard;
    QLabel *titleLabel;
    QPushButton *backBtn;
    QVBoxLayout *mainLayout;

    QLineEdit *searchEdit;
    QVBoxLayout *usersLayout;
    QWidget *usersContent;

    // Pagination controls
    QWidget *paginationWidget;
    QPushButton *prevPageBtn;
    QPushButton *nextPageBtn;
    QLabel *pageInfoLabel;

    int screenWidth;
    int screenHeight;
    QPoint mousePoint;

    QMap<QString, QWidget *> userItems;
    QString selectedUser;

    // Pagination variables
    int currentPage;
    int usersPerPage;
    int totalUsers;
    int totalPages;

    // Search variables
    QString currentSearchText;
    bool isSearching;
    std::vector<int> filteredIndices;

    // All user data
    std::vector<std::string> allEmails;
    std::vector<std::string> allNames;
    std::vector<int> allIds;
};

#endif  // USERMANAGEMENTWIDGET_H
