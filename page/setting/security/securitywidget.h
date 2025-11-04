#ifndef SECURITYWIDGET_H
#define SECURITYWIDGET_H

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

class QKeyBoard;

class SecurityWidget : public QWidget {
    Q_OBJECT

   public:
    explicit SecurityWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~SecurityWidget();

    void setKeyboard(QKeyBoard *keyboard) { this->keyBoard = keyboard; }

   signals:
    void backRequested();

   private slots:
    void onBackClicked();
    void onSaveConfigClicked();
    void onEditTextChanged();
    void onPasswordTextChanged(const QString &text);

   protected:
    bool eventFilter(QObject *obj, QEvent *e) override;

   private:
    void initUI();
    void createSecuritySection();
    void updateData();
    void updateButtonState();

    QKeyBoard *keyBoard;
    QLabel *titleLabel;
    QPushButton *backBtn;
    QVBoxLayout *mainLayout;

    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QPushButton *saveConfigBtn;

    int screenWidth;
    int screenHeight;
    bool isDataChanged;
};

#endif  // SECURITYWIDGET_H
