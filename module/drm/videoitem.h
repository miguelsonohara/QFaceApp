#ifndef VIDEOITEM_H
#define VIDEOITEM_H
#include <rga/RgaApi.h>
#include <rga/rga.h>
#include <rknn_face/face_control.h>

#include <QGraphicsObject>
#include <QImage>
#include <QMutex>
#include <QPixmap>
#include <QTimer>

#ifndef NAME_LEN
#define NAME_LEN 256
#endif

enum user_state {
    USER_STATE_FAKE,
    USER_STATE_REAL_UNREGISTERED,
    USER_STATE_REAL_REGISTERED_WHITE,
    USER_STATE_REAL_REGISTERED_BLACK
};

struct user_info {
    enum user_state state;
    char fullName[NAME_LEN];
    employee_data data;
};

struct VideoInfo {
    uchar *buf;
    RgaSURF_FORMAT format;
    int rotate;
    int width;
    int height;
};

struct FacialInfo {
    QRect boxRect;
    char fullName[NAME_LEN];
    bool real;
    enum user_state bBoxState;
    enum user_state infoBoxState;

    // for setFaceInfo
    uchar *faceBuf;
    QRect faceRect;
    int faceFormat;
};

struct InfoBox {
    QRectF infoRect;
    QRectF titleRect;
    QRectF ipRect;
    QRectF timeRect;
    QRectF nameRect;
    QRectF snapshotRect;
    QRectF clockRect;
    QString title;
};

class VideoItem : public QGraphicsObject {
    Q_OBJECT
   public:
    struct FacialInfo facial;
    VideoItem(const QRect &rect, QGraphicsItem *parent = nullptr);
    virtual ~VideoItem() override;

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;

    void render(uchar *buf, RgaSURF_FORMAT format, int rotate, int width, int height);
    bool setBoxRect(int left, int top, int right, int bottom);
    void setUserInfo(struct user_info *info, bool real);
    void setFaceInfo(void *ptr, int fmt, int width, int height, int x, int y, int w, int h);
    void setRegion(int x, int y, int w, int h);
    void clear();
    void setBackgroundVisible(bool visible);

   private:
    QRect displayRect;
    QRect regionRect;
    struct VideoInfo video;
    struct InfoBox infoBox;
    int *infoBoxBuf;
    unsigned int blend;
    QPixmap backgroundPixmap;
    bool showBackground;
    bool updateFace;

    RgaSURF_FORMAT rgaFormat;
    QImage defaultSnapshot;
    QImage imgFake;
    QImage imgRealUnregistered;
    QImage imgRealRegistered;

    QMutex mutex;
    QMutex faceMutex;

    struct timeval t0 = {0, 0};
    struct timeval t1 = {0, 0};
    double elapsed_seconds;
    QString date;
    QString oldUserName;
    QString currentTimeText;
    QString currentDateText;
    QTimer *clockTimer;

    void drawRegion(QPainter *painter);
    bool drawBox(QPainter *painter);
    void drawInfoBox(QPainter *painter, QImage *image);
    void drawSnapshot(QPainter *painter, QImage *image);
    void drawClock(QPainter *painter);

   private slots:
    void updateClock();
};

#endif  // VIDEOITEM_H
