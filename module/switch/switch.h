#ifndef SWITCH_H
#define SWITCH_H
#include <QtWidgets>

class Switch : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(int offset READ offset WRITE setOffset)
    Q_PROPERTY(QBrush brush READ brush WRITE setBrush)
    Q_PROPERTY(int switchHeight READ switchHeight WRITE setSwitchHeight)

   public:
    Switch(QWidget* parent = nullptr);
    Switch(const QBrush& brush, QWidget* parent = nullptr);

    QSize sizeHint() const override;

    bool isChecked() const {
        return _switch;
    }

    void setChecked(bool checked);

    QBrush brush() const {
        return _brush;
    }
    void setBrush(const QBrush& brsh) {
        _brush = brsh;
    }

    int offset() const {
        return _x;
    }
    void setOffset(int o) {
        _x = o;
        update();
    }

    int switchHeight() const {
        return _height;
    }
    void setSwitchHeight(int height) {
        _height = height;
        setOffset(_height / 2);
        _y = _height / 2;
        update();
    }

   signals:
    void toggled(bool checked);

   protected:
    void paintEvent(QPaintEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void enterEvent(QEvent*) override;

   private:
    bool _switch;
    qreal _opacity;
    int _x, _y, _height, _margin;
    QBrush _thumb, _track, _brush;
    QPropertyAnimation* _anim = nullptr;
};
#endif
