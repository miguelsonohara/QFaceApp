#include "switch.h"

Switch::Switch(QWidget *parent) : QAbstractButton(parent),
                                  _switch(false),
                                  _opacity(0.000),
                                  _height(16),
                                  _margin(3),
                                  _thumb("#d5d5d5"),
                                  _anim(new QPropertyAnimation(this, "offset", this)) {
    setOffset(_height / 2);
    _y = _height / 2;
    setBrush(QColor("#009688"));
}

Switch::Switch(const QBrush &brush, QWidget *parent) : QAbstractButton(parent),
                                                       _switch(false),
                                                       _opacity(0.000),
                                                       _height(16),
                                                       _margin(3),
                                                       _thumb("#d5d5d5"),
                                                       _anim(new QPropertyAnimation(this, "offset", this)) {
    setOffset(_height / 2);
    _y = _height / 2;
    setBrush(brush);
}

void Switch::paintEvent(QPaintEvent *e) {
    Q_UNUSED(e);
    QPainter p(this);
    p.setPen(Qt::NoPen);

    int trackHeight = _height - 2 * _margin;
    int thumbRadius = _height / 2;

    if (isEnabled()) {
        p.setBrush(_switch ? brush() : Qt::black);
        p.setOpacity(_switch ? 0.5 : 0.38);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.drawRoundedRect(QRect(_margin, _margin, width() - 2 * _margin, trackHeight),
                          trackHeight / 2.0, trackHeight / 2.0);
        p.setBrush(_thumb);
        p.setOpacity(1.0);
        p.drawEllipse(QRectF(offset() - thumbRadius, _y - thumbRadius,
                             thumbRadius * 2, thumbRadius * 2));
    } else {
        p.setBrush(Qt::black);
        p.setOpacity(0.12);
        p.drawRoundedRect(QRect(_margin, _margin, width() - 2 * _margin, trackHeight),
                          trackHeight / 2.0, trackHeight / 2.0);
        p.setOpacity(1.0);
        p.setBrush(QColor("#BDBDBD"));
        p.drawEllipse(QRectF(offset() - thumbRadius, _y - thumbRadius,
                             thumbRadius * 2, thumbRadius * 2));
    }
}

void Switch::setChecked(bool checked) {
    if (_switch != checked) {
        _switch = checked;
        _thumb = _switch ? _brush : QBrush("#d5d5d5");

        if (_switch) {
            _anim->setStartValue(_height / 2);
            _anim->setEndValue(width() - _height / 2);
            _anim->setDuration(120);
            _anim->start();
        } else {
            _anim->setStartValue(offset());
            _anim->setEndValue(_height / 2);
            _anim->setDuration(120);
            _anim->start();
        }

        update();
        // emit toggled(_switch);
    }
}

void Switch::mouseReleaseEvent(QMouseEvent *e) {
    if (e->button() & Qt::LeftButton) {
        _switch = _switch ? false : true;
        _thumb = _switch ? _brush : QBrush("#d5d5d5");
        if (_switch) {
            _anim->setStartValue(_height / 2);
            _anim->setEndValue(width() - _height / 2);
            _anim->setDuration(120);
            _anim->start();
        } else {
            _anim->setStartValue(offset());
            _anim->setEndValue(_height / 2);
            _anim->setDuration(120);
            _anim->start();
        }
        emit toggled(_switch);
    }
    QAbstractButton::mouseReleaseEvent(e);
}

void Switch::enterEvent(QEvent *e) {
    setCursor(Qt::PointingHandCursor);
    QAbstractButton::enterEvent(e);
}

QSize Switch::sizeHint() const {
    return QSize(2 * (_height + _margin), _height + 2 * _margin);
}
