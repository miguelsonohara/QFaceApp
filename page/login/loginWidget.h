#ifndef LOGINWIDGET_H
#define LOGINWIDGET_H

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

class QKeyBoard;

class LoginWidget : public QWidget {
    Q_OBJECT

   public:
    explicit LoginWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~LoginWidget() override;

    void setKeyboard(QKeyBoard *keyboard) { this->keyBoard = keyboard; }

   signals:
    void loginRequested(const QString &username, const QString &password);
    void closeRequested();

   private slots:
    void onLoginClicked();
    void onCloseClicked();
    void verifyLogin();
    void onAutoHideTimeout();
    void updateLoginButton();

   protected:
    bool eventFilter(QObject *obj, QEvent *e) override;

   private:
    void initUI();
    void showError(const QString &message);
    void getData();

    QKeyBoard *keyBoard;
    QLineEdit *userNameEdit;
    QLineEdit *passwordEdit;
    QPushButton *loginBtn;
    QPushButton *closeBtn;
    QLabel *errorLabel;
    QLabel *titleLabel;
    QTimer *errorTimeout;
    QString _username;
    QString _password;
    int screenWidth;
    int screenHeight;
};

#endif  // LOGINWIDGET_H
