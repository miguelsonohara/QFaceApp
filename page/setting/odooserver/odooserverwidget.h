#ifndef ODOOSERVERWIDGET_H
#define ODOOSERVERWIDGET_H

#include <QButtonGroup>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

class QKeyBoard;

class OdooServerWidget : public QWidget {
    Q_OBJECT

   public:
    explicit OdooServerWidget(int screenWidth, int screenHeight, QWidget *parent = nullptr);
    ~OdooServerWidget() override;

    void setKeyboard(QKeyBoard *keyboard) { this->keyBoard = keyboard; }
    void setNewDevice(bool isNewDevice);  // Thêm method mới

   signals:
    void backRequested();

   private slots:
    void onBackClicked();
    void onTestConnectionClicked();
    void onDeviceTypeChanged(QAbstractButton *button);
    void onManualCheckChanged();

   protected:
    bool eventFilter(QObject *obj, QEvent *e) override;

   private:
    void initUI();
    void createConnectionSection();
    void createDeviceTypeSection();
    void updateConnectionStatus(bool isOnline);
    void testConnection();
    void updateWidgetsState();
    void updateData();

    QKeyBoard *keyBoard;
    QLabel *titleLabel;
    QPushButton *backBtn;
    QVBoxLayout *mainLayout;

    QLabel *statusLabel;
    QLabel *statusValueLabel;
    QLineEdit *hostEdit;
    QLineEdit *apiKeyEdit;
    QPushButton *testConnectionBtn;

    // Device type section
    QButtonGroup *deviceTypeGroup;
    QCheckBox *boxInCheckBox;
    QCheckBox *boxOutCheckBox;
    QCheckBox *boxInOutCheckBox;

    // Manual check section
    QWidget *manualCheckWidget;
    QCheckBox *manualCheckBox;
    QLabel *manualCheckNoteLabel;

    // Widgets
    QWidget *hostWidget;
    QWidget *apiKeyWidget;
    QWidget *deviceTypeWidget;
    QWidget *buttonWidget;
    QWidget *noteWidget;

    int screenWidth;
    int screenHeight;
    bool isNewDevice;
};

#endif  // ODOOSERVERWIDGET_H
