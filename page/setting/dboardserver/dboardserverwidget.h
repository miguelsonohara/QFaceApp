#ifndef DBOARDSERVERWIDGET_H
#define DBOARDSERVERWIDGET_H

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

class QKeyBoard;

class DBoardServerWidget : public QWidget {
    Q_OBJECT

   public:
    explicit DBoardServerWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~DBoardServerWidget();

    void setKeyboard(QKeyBoard *keyboard) { this->keyBoard = keyboard; }

   signals:
    void backRequested();

   private slots:
    void onBackClicked();
    void onTestConnectionClicked();
    void onEditTextChanged();
    void onAccessTokenTextChanged(const QString &text);

   protected:
    bool eventFilter(QObject *obj, QEvent *e) override;

   private:
    void initUI();
    void createConnectionSection();
    void updateConnectionStatus(int status);
    void testConnection();
    void updateData();
    void updateButtonState();

    QKeyBoard *keyBoard;
    QLabel *titleLabel;
    QPushButton *backBtn;
    QVBoxLayout *mainLayout;

    QLabel *statusLabel;
    QLabel *statusValueLabel;
    QLineEdit *hostEdit;
    QLineEdit *accessTokenEdit;
    QLineEdit *portEdit;
    QPushButton *testConnectionBtn;

    int screenWidth;
    int screenHeight;
    bool isDataChanged;

    QString host;
    QString accessToken;
    QString port;
};

#endif  // DBOARDSERVERWIDGET_H
