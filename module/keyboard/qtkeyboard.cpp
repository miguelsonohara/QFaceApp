#include "qtkeyboard.h"

#include <QDebug>
#include <QDesktopWidget>
#include <QTimer>

#include "ui_qtkeyboard.h"

QKeyBoard *QKeyBoard::_instance = nullptr;
#define str_board_close "Close"
#define SHIFT_ON "SHIFT"
#define SHIFT_OFF "shift"

QKeyBoard::QKeyBoard(QWidget *parent) : QWidget(parent),
                                        ui(new Ui::QKeyBoard),
                                        isShiftOn(false),
                                        lineEdit(nullptr),
                                        mousePressed(false) {
    availableGeometry = QApplication::desktop()->availableGeometry();

    ui->setupUi(this);
    ui->btna->setProperty("btnLetter", true);
    ui->btnb->setProperty("btnLetter", true);
    ui->btnc->setProperty("btnLetter", true);
    ui->btnd->setProperty("btnLetter", true);
    ui->btne->setProperty("btnLetter", true);
    ui->btnf->setProperty("btnLetter", true);
    ui->btng->setProperty("btnLetter", true);
    ui->btnh->setProperty("btnLetter", true);
    ui->btni->setProperty("btnLetter", true);
    ui->btnj->setProperty("btnLetter", true);
    ui->btnk->setProperty("btnLetter", true);
    ui->btnl->setProperty("btnLetter", true);
    ui->btnm->setProperty("btnLetter", true);
    ui->btnn->setProperty("btnLetter", true);
    ui->btno->setProperty("btnLetter", true);
    ui->btnp->setProperty("btnLetter", true);
    ui->btnq->setProperty("btnLetter", true);
    ui->btnr->setProperty("btnLetter", true);
    ui->btns->setProperty("btnLetter", true);
    ui->btnt->setProperty("btnLetter", true);
    ui->btnu->setProperty("btnLetter", true);
    ui->btnv->setProperty("btnLetter", true);
    ui->btnw->setProperty("btnLetter", true);
    ui->btnx->setProperty("btnLetter", true);
    ui->btny->setProperty("btnLetter", true);
    ui->btnz->setProperty("btnLetter", true);

    ui->gridLayout->setSpacing(6);
    ui->verticalLayout_2->setSpacing(10);

    resize(availableGeometry.width(), availableGeometry.width() / 3);

    QString btnStyle =
        "QPushButton {"
        "    color: rgb(60, 60, 60);"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgb(250, 250, 255),"
        "        stop:0.5 rgb(240, 240, 250),"
        "        stop:1 rgb(230, 230, 245));"
        "    border: 1px solid rgb(200, 200, 220);"
        "    border-radius: 8px;"
        "    padding: 11px;"
        "}"
        "QPushButton:pressed {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgb(200, 220, 255),"
        "        stop:0.5 rgb(190, 210, 250),"
        "        stop:1 rgb(180, 200, 245));"
        "    border: 1px solid rgb(150, 170, 220);"
        "}";

    QFont font;
    font.setPixelSize(availableGeometry.height() / 35);
    setWindowFlags(Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint);
    connect(qApp, SIGNAL(focusChanged(QWidget *, QWidget *)),
            this, SLOT(slot_onApplicationFocusChanged(QWidget *, QWidget *)));
    qApp->installEventFilter(this);

    QList<QPushButton *> btns = this->findChildren<QPushButton *>();
    foreach (QPushButton *button, btns) {
        connect(button, SIGNAL(clicked()), this, SLOT(btn_clicked()));
        button->setFont(font);
        button->setStyleSheet(btnStyle);
    }

    hidePanel();
}

QKeyBoard::~QKeyBoard() {
    delete ui;
    _instance = nullptr;
}

void QKeyBoard::changeInputType(bool on) {
    QString str;
    ui->btnShift->setText(on ? SHIFT_ON : SHIFT_OFF);
    QList<QPushButton *> buttons = this->findChildren<QPushButton *>();
    foreach (QPushButton *button, buttons) {
        if (button->property("btnLetter").toBool()) {
            if (on)
                button->setText(button->text().toUpper());
            else
                button->setText(button->text().toLower());
        } else if (!button->objectName().compare("btnApostrophe")) {
            button->setText(on ? "\"" : "\'");
        } else if (!button->objectName().compare("btnBackslash")) {
            button->setText(on ? "|" : "\\");
        } else if (!button->objectName().compare("btnComma")) {
            button->setText(on ? "<" : ",");
        } else if (!button->objectName().compare("btnDash")) {
            button->setText(on ? "_" : "-");
        } else if (!button->objectName().compare("btnDot")) {
            button->setText(on ? ">" : ".");
        } else if (!button->objectName().compare("btnEquals")) {
            button->setText(on ? "+" : "=");
        } else if (!button->objectName().compare("btnSemicolon")) {
            button->setText(on ? ":" : ";");
        } else if (!button->objectName().compare("btnSlash")) {
            button->setText(on ? "?" : "/");
        } else if (!button->objectName().compare("btnOther1")) {
            button->setText(on ? "~" : "`");
        } else if (!button->objectName().compare("btnOther2")) {
            button->setText(on ? "{" : "[");
        } else if (!button->objectName().compare("btnOther3")) {
            button->setText(on ? "}" : "]");
        } else if (!button->objectName().compare("btn1")) {
            button->setText(on ? "!" : "1");
        } else if (!button->objectName().compare("btn2")) {
            button->setText(on ? "@" : "2");
        } else if (!button->objectName().compare("btn3")) {
            button->setText(on ? "#" : "3");
        } else if (!button->objectName().compare("btn4")) {
            button->setText(on ? "$" : "4");
        } else if (!button->objectName().compare("btn5")) {
            button->setText(on ? "%" : "5");
        } else if (!button->objectName().compare("btn6")) {
            button->setText(on ? "^" : "6");
        } else if (!button->objectName().compare("btn7")) {
            button->setText(on ? "&&" : "7");
        } else if (!button->objectName().compare("btn8")) {
            button->setText(on ? "*" : "8");
        } else if (!button->objectName().compare("btn9")) {
            button->setText(on ? "(" : "9");
        } else if (!button->objectName().compare("btn0")) {
            button->setText(on ? ")" : "0");
        }
    }
}

void QKeyBoard::showPanel() {
    isShiftOn = false;
    changeInputType(isShiftOn);
    this->setVisible(true);
}

void QKeyBoard::hidePanel() {
    this->setVisible(false);
}

void QKeyBoard::slot_onApplicationFocusChanged(QWidget *, QWidget *nowWidget) {
    if (nowWidget != nullptr && !this->isAncestorOf(nowWidget)) {
        if (nowWidget->inherits("QLineEdit")) {
            lineEdit = (QLineEdit *)nowWidget;
            showPanel();
        } else {
            hidePanel();
        }

        resize(availableGeometry.width(), height());
        move(0, availableGeometry.height() - height());
    }
}

void QKeyBoard::focusLineEdit(QLineEdit *edit) {
    if (!edit || lineEdit == edit)
        return;

    lineEdit = edit;

    resize(availableGeometry.width(), height());
    move(0, availableGeometry.height() - height());
}

void QKeyBoard::btn_clicked() {
    if (lineEdit == nullptr)
        return;

    QPushButton *button = (QPushButton *)sender();
    QString objectName = button->objectName();
    if (objectName == "btnBackspace") {
        lineEdit->backspace();
    } else if (objectName == "btnClose") {
        // foucs other widget first.
        if (lineEdit && lineEdit->parentWidget())
            lineEdit->parentWidget()->setFocus();
        hidePanel();
    } else if (objectName == "btnSpace") {
        insertValue(" ");
    } else if (objectName == "btnShift") {
        isShiftOn = (isShiftOn == true) ? false : true;
        changeInputType(isShiftOn);
    } else {
        QString value = button->text();
        if (objectName == "btn7" && ui->btnShift->text() == SHIFT_ON) {
            value = "&";
        }
        insertValue(value);
    }
}

void QKeyBoard::insertValue(const QString &value) {
    // if (lineEdit->text().length() < 20)
    lineEdit->insert(value);
}
