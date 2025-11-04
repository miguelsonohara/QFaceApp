#ifndef WLANPASSWORDDIALOG_H
#define WLANPASSWORDDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "module/keyboard/qtkeyboard.h"

class WLANPasswordDialog : public QDialog {
    Q_OBJECT

   public:
    explicit WLANPasswordDialog(int screenWidth, int screenHeight, const QString &ssid, QWidget *parent = nullptr);
    ~WLANPasswordDialog() override;

    void setKeyboard(QKeyBoard *keyboard) { this->keyBoard = keyboard; }

   signals:
    void connectRequested(const QString &ssid, const QString &password);

   private slots:
    void onConnectClicked();
    void onCancelClicked();
    void updateConnectButton();

   protected:
    bool eventFilter(QObject *obj, QEvent *e) override;
    void hideEvent(QHideEvent *event) override;
    void paintEvent(QPaintEvent *) override;

   private:
    void initUI();

    QKeyBoard *keyBoard;
    QLineEdit *passwordEdit;
    QPushButton *connectBtn;
    QPushButton *cancelBtn;
    QLabel *ssidLabel;
    int screenWidth;
    int screenHeight;
    QString ssid;
};

#endif  // WLANPASSWORDDIALOG_H
