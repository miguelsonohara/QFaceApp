#include "videoitem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <QDateTime>
#include <QPaintEngine>
#include <QPainter>
#include <QtWidgets>

VideoItem::VideoItem(const QRect &rect, QGraphicsItem *parent)
    : QGraphicsObject(parent), showBackground(true) {
#ifdef QT_EGLFS
    rgaFormat = RK_FORMAT_RGBA_8888;
#elif defined QT_FB_DRM_RGB565
    rgaFormat = RK_FORMAT_RGB_565;
#else
    rgaFormat = RK_FORMAT_RGBA_8888;
#endif
    blend = 0xFF0405;
    displayRect = rect;
    regionRect.setCoords(0, 0, -1, -1);
    infoBox.infoRect.setRect(displayRect.x() + 10,
                             (displayRect.height()) * 4 / 5 - 90,
                             displayRect.width() - 20,
                             (displayRect.height()) / 5 + 80);
    infoBox.titleRect = infoBox.infoRect.adjusted(displayRect.width() / 10, displayRect.height() / 20, 0, 0);
    infoBox.ipRect = infoBox.titleRect.adjusted(0, displayRect.height() / 100 + 10, 0, 0);
    infoBox.timeRect = infoBox.ipRect.adjusted(0, displayRect.height() / 20 + 10, 0, 0);
    infoBox.nameRect = infoBox.timeRect.adjusted(0, displayRect.height() / 30 + 10, 0, 0);
    infoBox.clockRect = QRectF(displayRect.width() / 2 - displayRect.width() / 3,
                               displayRect.y() + 450,
                               displayRect.width() / 1.5,
                               displayRect.height() / 7);

    int size = displayRect.width() / 4;
    infoBox.snapshotRect = QRectF(displayRect.width() - size - 50,
                                  infoBox.infoRect.y() + (infoBox.infoRect.height() - size) / 2, size, size);
    facial.faceRect.setCoords(0, 0, -1, -1);
    facial.faceBuf = (uchar *)malloc(infoBox.snapshotRect.width() * infoBox.snapshotRect.height() * 3);
    if (!facial.faceBuf)
        qDebug("faceBuf malloc failed");

    infoBox.title = tr("Face Recognition");

    // Load background image
    backgroundPixmap.load(":/images/background.png");
    if (backgroundPixmap.isNull()) {
        qDebug("Failed to load background image");
    }

    defaultSnapshot.load(":/images/default_user_face.png");
    imgFake.load(":/images/yellow-BG_blur.png");
    imgRealUnregistered.load(":/images/red-BG_blur.png");
    imgRealRegistered.load(":/images/green-BG_blur.png");

    clockTimer = new QTimer(this);
    connect(clockTimer, &QTimer::timeout, this, &VideoItem::updateClock);
    clockTimer->start(1000);
    updateClock();
}

VideoItem::~VideoItem() {
    if (infoBoxBuf) {
        free(infoBoxBuf);
        infoBoxBuf = nullptr;
    }

    if (facial.faceBuf) {
        free(facial.faceBuf);
        facial.faceBuf = nullptr;
    }

    if (clockTimer) {
        clockTimer->stop();
        delete clockTimer;
        clockTimer = nullptr;
    }
}

void VideoItem::updateClock() {
    if (showBackground) {
        QDateTime currentTime = QDateTime::currentDateTime();
        QString newTimeText = currentTime.toString("hh:mm");
        if (newTimeText != currentTimeText) {
            currentTimeText = newTimeText;
            currentDateText = currentTime.toString("dddd, MMMM d, yyyy");
            update(infoBox.clockRect);
        }
    }
}

static int rgaPrepareInfo(uchar *buf, RgaSURF_FORMAT format, QRectF rect,
                          int sw, int sh, rga_info_t *info) {
    memset(info, 0, sizeof(rga_info_t));

    info->fd = -1;
    info->virAddr = buf;
    info->mmuFlag = 1;

    return rga_set_rect(&info->rect, static_cast<int>(rect.x()), static_cast<int>(rect.y()),
                        static_cast<int>(rect.width()), static_cast<int>(rect.height()), sw, sh, format);
}

static int rgaDrawImage(uchar *src, RgaSURF_FORMAT src_format, QRectF srcRect,
                        int src_sw, int src_sh, uchar *dst, RgaSURF_FORMAT dst_format,
                        QRectF dstRect, int dst_sw, int dst_sh, int rotate, unsigned int blend) {
    static int rgaSupported = 1;
    static int rgaInited = 0;
    rga_info_t srcInfo;
    rga_info_t dstInfo;

    memset(&srcInfo, 0, sizeof(rga_info_t));
    memset(&dstInfo, 0, sizeof(rga_info_t));

    if (!rgaSupported)
        return -1;

    if (!rgaInited) {
        if (c_RkRgaInit() < 0) {
            rgaSupported = 0;
            return -1;
        }

        rgaInited = 1;
    }

    if (rgaPrepareInfo(src, src_format, srcRect, src_sw, src_sh, &srcInfo) < 0)
        return -1;

    if (rgaPrepareInfo(dst, dst_format, dstRect, dst_sw, dst_sh, &dstInfo) < 0)
        return -1;

    srcInfo.rotation = rotate;
    if (blend)
        srcInfo.blend = blend;

    return c_RkRgaBlit(&srcInfo, &dstInfo, nullptr);
}

void VideoItem::render(uchar *buf, RgaSURF_FORMAT format, int rotate, int width, int height) {
    mutex.lock();
    video.buf = buf;
    video.format = format;
    video.rotate = rotate;
    video.width = width;
    video.height = height;
    mutex.unlock();
}

void VideoItem::setUserInfo(struct user_info *info, bool real) {
    mutex.lock();
    if (info) {
        facial.bBoxState = info->state;
        facial.infoBoxState = info->state;
        QString newName = QString::fromUtf8(info->fullName);
        if (newName != QString::fromUtf8(facial.fullName)) {
            QDateTime time = QDateTime::currentDateTime();
            date = time.toString("yyyy-MM-dd hh:mm:ss");
            info->data.time = date.toUtf8().constData();
            info->data.type = "box_io";
            if ((info->state == USER_STATE_REAL_REGISTERED_WHITE) || (info->state == USER_STATE_REAL_UNREGISTERED)) {
                updateFace = true;
            }
            attendanceSet(info->data);
        }
        memset(facial.fullName, 0, NAME_LEN);
        strncpy(facial.fullName, info->fullName, strlen(info->fullName));
    }
    gettimeofday(&t0, nullptr);
    facial.real = real;
    mutex.unlock();
}

void VideoItem::setFaceInfo(void *ptr, int fmt, int width, int height, int x, int y, int w, int h) {
    mutex.lock();
    if (!updateFace) {
        mutex.unlock();
        return;
    }
    updateFace = false;
    mutex.unlock();
    if (!ptr)
        return;

    faceMutex.lock();
    int s_x, s_y, s_w, s_h;
    if (w < h) {
        s_w = h;
        s_h = s_w;
        s_x = x - (s_w - w) / 2;
        s_y = y;
    } else {
        s_w = w;
        s_h = s_w;
        s_x = x;
        s_y = y - (s_h - h) / 2;
    }

    QRectF srcRect(s_x, s_y, s_w, s_h);
    facial.faceRect.setRect(0, 0, infoBox.snapshotRect.width(), infoBox.snapshotRect.height());
    facial.faceFormat = fmt;
    rgaDrawImage(static_cast<uchar *>(ptr), static_cast<RgaSURF_FORMAT>(fmt), srcRect, width, height,
                 facial.faceBuf, static_cast<RgaSURF_FORMAT>(fmt), facial.faceRect,
                 facial.faceRect.width(), facial.faceRect.height(), 0, 0);

    faceMutex.unlock();
}

bool VideoItem::setBoxRect(int left, int top, int right, int bottom) {
    bool ret = false;
    mutex.lock();
    if (left == 0 && top == 0 && right == 0 && bottom == 0) {
        facial.boxRect.setCoords(0, 0, -1, -1);
        if (facial.bBoxState != USER_STATE_REAL_REGISTERED_BLACK) {
            facial.bBoxState = USER_STATE_REAL_REGISTERED_BLACK;
        }
        mutex.unlock();
        return ret;
    }
    if (facial.boxRect.left() != left || facial.boxRect.top() != top ||
        facial.boxRect.right() != right || facial.boxRect.bottom() != bottom) {
        facial.boxRect.setCoords(left, top, right, bottom);

        if (facial.boxRect.isEmpty())
            clear();

        ret = true;
    }
    mutex.unlock();
    return ret;
}

void VideoItem::setRegion(int x, int y, int w, int h) {
    mutex.lock();
    if (x == 0 && y == 0 && w == displayRect.width() && h == displayRect.height())
        regionRect.setCoords(0, 0, -1, -1);
    else
        regionRect.setRect(x, y, w, h);
    mutex.unlock();
}

void VideoItem::clear() {
    faceMutex.lock();
    memset(facial.fullName, 0, NAME_LEN);
    facial.bBoxState = USER_STATE_REAL_REGISTERED_BLACK;
    facial.infoBoxState = USER_STATE_REAL_REGISTERED_BLACK;
    facial.faceRect.setCoords(0, 0, -1, -1);
    facial.boxRect.setCoords(0, 0, -1, -1);
    faceMutex.unlock();
}

void VideoItem::setBackgroundVisible(bool visible) {
    mutex.lock();
    showBackground = visible;
    if (!visible) {
        clear();
    }
    mutex.unlock();
}

void VideoItem::drawSnapshot(QPainter *painter, QImage *image) {
    if ((facial.infoBoxState == USER_STATE_FAKE)) {
        painter->drawImage(infoBox.snapshotRect, defaultSnapshot);
        return;
    }

    faceMutex.lock();
    if (!facial.faceBuf || facial.faceRect.isEmpty()) {
        faceMutex.unlock();
        painter->drawImage(infoBox.snapshotRect, defaultSnapshot);
        return;
    }

    QRectF dstRect(infoBox.snapshotRect.x(), infoBox.snapshotRect.y(), infoBox.snapshotRect.width(), infoBox.snapshotRect.height());
    rgaDrawImage(static_cast<uchar *>(facial.faceBuf), static_cast<RgaSURF_FORMAT>(facial.faceFormat), facial.faceRect,
                 facial.faceRect.width(), facial.faceRect.height(),
                 image->bits(), rgaFormat, dstRect,
                 image->width(), image->height(), 0, blend);
    faceMutex.unlock();
}

void VideoItem::drawInfoBox(QPainter *painter, QImage *image) {
    int flags;
    QFont font;
    flags = Qt::AlignTop | Qt::AlignLeft | Qt::TextWordWrap;
    QString name = QString::fromUtf8(facial.fullName);
    switch (facial.infoBoxState) {
    case USER_STATE_FAKE:
        painter->drawImage(infoBox.infoRect, imgFake);
        break;
    case USER_STATE_REAL_UNREGISTERED:
        painter->drawImage(infoBox.infoRect, imgRealUnregistered);
        break;
    case USER_STATE_REAL_REGISTERED_WHITE:
        painter->drawImage(infoBox.infoRect, imgRealRegistered);
        break;
    }
    font.setPixelSize(35);
    font.setBold(true);
    painter->setFont(font);
    painter->setPen(QPen(Qt::white));
    painter->drawText(infoBox.titleRect, flags, infoBox.title);

    font.setPixelSize(28);
    font.setBold(false);
    painter->setFont(font);
    painter->drawText(infoBox.timeRect, flags, date);
    painter->drawText(infoBox.nameRect, flags, name);
    drawSnapshot(painter, image);
}

bool VideoItem::drawBox(QPainter *painter) {
    int w, h;
    if (facial.boxRect.isEmpty()) {
        return false;
    }
    w = facial.boxRect.right() - facial.boxRect.left();
    h = facial.boxRect.bottom() - facial.boxRect.top();
    switch (facial.bBoxState) {
    case USER_STATE_FAKE:
        painter->setPen(QPen(QColor(255, 145, 77), 4));
        break;
    case USER_STATE_REAL_UNREGISTERED:
        painter->setPen(QPen(QColor(213, 0, 0), 4));
        break;
    case USER_STATE_REAL_REGISTERED_WHITE:
        painter->setPen(QPen(QColor(0, 113, 72), 4));
        break;
    case USER_STATE_REAL_REGISTERED_BLACK:
        painter->setPen(QPen(Qt::white, 4));
        break;
    }
    painter->setBrush(QColor(255, 255, 255, 0));
    painter->drawRoundedRect(facial.boxRect.left(), facial.boxRect.top(), w, h, 25.0, 25.0);
    return true;
}

void VideoItem::drawRegion(QPainter *painter) {
    if (regionRect.isEmpty())
        return;

    QFont font;
    QString title = tr("人脸ROI区域");
    QRectF titleRect = regionRect.adjusted(10, 10, 0, 0);
    int flags = Qt::AlignTop | Qt::AlignLeft | Qt::TextWordWrap;
    font.setPixelSize(40);
    painter->setFont(font);

    painter->setPen(QPen(Qt::yellow, 2));
    painter->drawText(titleRect, flags, title);
    painter->setBrush(QColor(255, 255, 255, 0));
    painter->drawRect(regionRect);
}

void VideoItem::drawClock(QPainter *painter) {
    QFont font;
    font.setPixelSize(120);
    font.setBold(true);
    painter->setFont(font);
    painter->setPen(Qt::NoPen);
    painter->drawRect(infoBox.clockRect);
    painter->setPen(QPen(Qt::red));
    painter->drawText(infoBox.clockRect.adjusted(5, 5, -5, -5), Qt::AlignHCenter | Qt::AlignTop, currentTimeText);

    font.setPixelSize(30);
    font.setBold(false);
    painter->setFont(font);
    QRectF dateRect = infoBox.clockRect.adjusted(5, 60, -5, -5);
    painter->drawText(dateRect, Qt::AlignHCenter | Qt::AlignBottom, currentDateText);
}

QRectF VideoItem::boundingRect() const {
    return QRectF(displayRect.x(), displayRect.y(), displayRect.width(), displayRect.height());
}

void VideoItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) {
    if (!painter->paintEngine())
        return;

    Q_UNUSED(option);
    Q_UNUSED(widget);
    mutex.lock();
    do {
        if (showBackground && !backgroundPixmap.isNull()) {
            painter->drawPixmap(boundingRect(), backgroundPixmap, QRectF(0, 0, backgroundPixmap.width(), backgroundPixmap.height()));
            drawClock(painter);
            break;
        }

        if (video.buf == nullptr) {
            break;
        }

        QImage *image = static_cast<QImage *>(painter->paintEngine()->paintDevice());
        if (image->isNull()) {
            break;
        }

        QRectF srcRect(436, 0, 408, video.height);
        QRectF dstRect(0, 0, image->width(), image->height());
        int ret = rgaDrawImage(video.buf, video.format, srcRect, video.width, video.height,
                               image->bits(), rgaFormat, dstRect, image->width(),
                               image->height(), video.rotate, 0);

        if (ret < 0) {
            break;
        }
        drawBox(painter);
        gettimeofday(&t1, nullptr);
        elapsed_seconds = (t1.tv_sec - t0.tv_sec) + (t1.tv_usec - t0.tv_usec) / 1000000.0;
        if (elapsed_seconds < 2.0) {
            drawInfoBox(painter, image);
        } else {
            if (!QString::fromUtf8(facial.fullName).isEmpty()) {
                memset(facial.fullName, 0, NAME_LEN);
            }
        }
    } while (0);

    video.buf = nullptr;
    mutex.unlock();
}
