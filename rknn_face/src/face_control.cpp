#include "face_control.h"

#include <pthread.h>
#include <unistd.h>

#include <chrono>
#include <list>
#include <queue>
#include <unordered_map>

#include "database.h"
#include "face_align.h"
#include "face_detect.h"
#include "face_feature.h"
#include "gpio.h"
#include "integrate.h"
#include "logger.h"
#include "play_wav.h"
#include "tof.h"
#include "usb_camera_ir_uvc.h"
#include "usb_camera_uvc.h"

#define DET_BUF_NUM 2
#define RGB_BPP 24
#define DEFAULT_FACE_NUMBER 100000
#define EMB_SIZE 512 * 4
#define NAME_SIZE 64
#define EMAIL_SIZE 64
#define MAX_DISTANCE 1900

#define TAG "face_control"

typedef struct {
    bo_t bo;
    int fd;
    int id;
    void* buf;
    retinaface_result face;
} face_buf;

static Logger* logger = get_logger();

static std::list<face_buf*> g_det_ready;
static std::list<face_buf*> g_det_free;
static bool g_detect_flag;
static bool g_feature_flag;
static pthread_mutex_t g_det_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_liveness_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_result_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_detect_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_detect_cond = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cond = PTHREAD_COND_INITIALIZER;

static pthread_mutex_t p_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_data_mutex = PTHREAD_MUTEX_INITIALIZER;

static pthread_mutex_t attendance_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t attendance_cond = PTHREAD_COND_INITIALIZER;

static pthread_t g_detect_tid;
static pthread_t g_tid;
static pthread_t g_server_get;
static pthread_t g_server_post;
static pthread_t g_tof_read;

static face_buf g_detect[DET_BUF_NUM];
static bo_t g_liveness_bo;
static int g_liveness_fd = -1;
static face_buf g_feature;

static int imgWidth;
static int imgHeight;
static int retryFeature = 0;
static int retryLiveness = 0;

void (*callbackBox)(int, int, int, int);
void (*callbackInfo)(employee_data, float, bool);
void (*callbackFace)(void* ptr, int fmt, int width, int height, int x, int y, int w, int h);
void (*callbackControl)(bool);
static FaceDetect addUserDetect;
static FaceDetect faceDetect;
static FaceDetect irDetect;
static FaceFeature facefeature;
static retinaface_result livenessResult;
static Integrate integrate;
static void* g_face_data = NULL;
static int g_face_index = 0;

static size_t d_size = EMB_SIZE;
static size_t i_size = sizeof(int);
static size_t n_size = NAME_SIZE;
static size_t e_size = EMAIL_SIZE;
static size_t d_off = 0;
static size_t i_off = d_size;
static size_t n_off = i_off + i_size;
static size_t e_off = n_off + n_size;
static size_t sum_size = d_size + i_size + n_size + e_size;

static std::vector<std::vector<float>> employeeEmbeding;
static std::vector<std::string> employeeEmail;
static std::vector<std::string> employeeName;
static std::vector<int> employeeId;

static std::queue<employee_data> attendanceQueue;

/* flash led mode:
    0: off
    1: auto (when someone auto flash in low light conditions)
    2: always (when someone is there the flash is always on)
*/
static int flashLedMode = 1;
static bool flashTriggerAtMode = false;

static void rockface_control_detect_wait(void) {
    pthread_mutex_lock(&g_detect_mutex);
    if (g_detect_flag) {
        pthread_cond_wait(&g_detect_cond, &g_detect_mutex);
    }
    g_detect_flag = true;
    pthread_mutex_unlock(&g_detect_mutex);
}

static void rockface_control_detect_signal(void) {
    pthread_mutex_lock(&g_detect_mutex);
    g_detect_flag = false;
    pthread_cond_signal(&g_detect_cond);
    pthread_mutex_unlock(&g_detect_mutex);
}

static int rockface_control_wait(void) {
    int ret;
    pthread_mutex_lock(&g_mutex);
    if (g_feature_flag) {
#define TIMEOUT_US 100000
#define ONE_MIN_US 1000000
        struct timeval now;
        struct timespec out;
        gettimeofday(&now, NULL);
        if (now.tv_usec + TIMEOUT_US >= ONE_MIN_US) {
            out.tv_sec = now.tv_sec + 1;
            out.tv_nsec = (now.tv_usec + TIMEOUT_US - ONE_MIN_US) * 1000;
        } else {
            out.tv_sec = now.tv_sec;
            out.tv_nsec = (now.tv_usec + TIMEOUT_US) * 1000;
        }
        ret = pthread_cond_timedwait(&g_cond, &g_mutex, &out);
    }
    pthread_mutex_unlock(&g_mutex);
    return ret;
}

static void rockface_control_signal(void) {
    pthread_mutex_lock(&g_mutex);
    g_feature_flag = false;
    pthread_cond_signal(&g_cond);
    pthread_mutex_unlock(&g_mutex);
}

static inline void camrgb_inc_fps(void) {
    static int fps = 0;
    static struct timeval t0;
    struct timeval t1;
    if (!flashTriggerAtMode) {
        return;
    }
    fps++;
    gettimeofday(&t1, NULL);
    if (t1.tv_usec - t0.tv_usec > 500000) {
        fps = 0;
        gettimeofday(&t0, NULL);
    } else if ((t1.tv_sec - t0.tv_sec) * 1000000 + (t1.tv_usec - t0.tv_usec) > 500000) {
        if (fps * 2 < 20 && flashLedMode == 1 && flashTriggerAtMode) {
            flashLedControl(1);
            flashTriggerAtMode = false;
        }
        fps = 0;
        gettimeofday(&t0, NULL);
    }
}

void faceConvertDetect(void* buf, int id, RgaSURF_FORMAT fmt) {
    face_buf* frame;
    camrgb_inc_fps();
    pthread_mutex_lock(&g_det_lock);
    if (g_det_free.empty()) {
        pthread_mutex_unlock(&g_det_lock);
        return;
    } else {
        frame = g_det_free.front();
        g_det_free.pop_front();
        pthread_mutex_unlock(&g_det_lock);
    }
    rga_info_t src, dst;
    memset(&src, 0, sizeof(rga_info_t));
    src.fd = -1;
    src.virAddr = buf;
    src.mmuFlag = 1;
    src.rotation = 0;
    rga_set_rect(&src.rect, 0, 0, imgWidth, imgHeight, imgWidth, imgHeight, fmt);
    memset(&dst, 0, sizeof(rga_info_t));
    dst.fd = -1;
    dst.virAddr = frame->bo.ptr;
    dst.mmuFlag = 1;
    rga_set_rect(&dst.rect, faceDetect.letter_box.x_pad, faceDetect.letter_box.y_pad,
                 faceDetect.newWidth, faceDetect.newHeight, faceDetect.width, faceDetect.height, RK_FORMAT_RGB_888);
    if (c_RkRgaBlit(&src, &dst, NULL)) {
        LOG_WARNING(TAG, "RgaBlit fail");
        pthread_mutex_lock(&g_det_lock);
        g_det_free.push_back(frame);
        pthread_mutex_unlock(&g_det_lock);
        return;
    }
    frame->buf = frame->bo.ptr;
    frame->id = id;

    pthread_mutex_lock(&g_det_lock);
    g_det_ready.push_back(frame);
    pthread_mutex_unlock(&g_det_lock);
    rockface_control_detect_signal();
}

void faceConvertFeature(void* buf, int id, RgaSURF_FORMAT fmt) {
    rga_info_t src, dst;
    if (!g_feature_flag || g_feature.id)
        return;
    memset(&src, 0, sizeof(rga_info_t));
    src.fd = -1;
    src.virAddr = buf;
    src.mmuFlag = 1;
    src.rotation = 0;
    rga_set_rect(&src.rect, 0, 0, imgWidth, imgHeight, imgWidth, imgHeight, fmt);

    dst.fd = -1;
    dst.virAddr = g_feature.bo.ptr;
    dst.mmuFlag = 1;
    rga_set_rect(&dst.rect, 0, 0, imgWidth, imgHeight, imgWidth, imgHeight, RK_FORMAT_BGR_888);
    if (c_RkRgaBlit(&src, &dst, NULL)) {
        LOG_WARNING(TAG, "RgaBlit fail");
        return;
    }
    g_feature.buf = g_feature.bo.ptr;
    g_feature.id = id;
}

void faceConvertLiveness(void* buf, int id, RgaSURF_FORMAT fmt) {
    rga_info_t src, dst;
    retinaface_result result;
    memset(&src, 0, sizeof(rga_info_t));
    src.fd = -1;
    src.virAddr = buf;
    src.mmuFlag = 1;
    src.rotation = 0;
    rga_set_rect(&src.rect, 0, 0, imgWidth, imgHeight, imgWidth, imgHeight, fmt);
    memset(&dst, 0, sizeof(rga_info_t));
    dst.fd = -1;
    dst.virAddr = g_liveness_bo.ptr;
    dst.mmuFlag = 1;
    rga_set_rect(&dst.rect, irDetect.letter_box.x_pad, irDetect.letter_box.y_pad,
                 irDetect.newWidth, irDetect.newHeight, irDetect.width, irDetect.height, RK_FORMAT_RGB_888);
    if (c_RkRgaBlit(&src, &dst, NULL)) {
        LOG_WARNING(TAG, "RgaBlit fail");
        return;
    }
    irDetect.faceDetectInfer(g_liveness_bo.ptr, &result);
    // if (irDetect.faceDetectInfer(g_liveness_bo.ptr, &result) <= 0) {
    //     return;
    // }
    // printf("IR face num: %d\n", result.count);
    pthread_mutex_lock(&g_liveness_lock);
    livenessResult = result;
    pthread_mutex_unlock(&g_liveness_lock);
}

static int checkFaceRegion(int l, int t, int r, int b) {
    if (l < 436 || r > 844 || t < 10 || b > 710) {
        return -1;
    }
    if ((r - l) < 100) {
        return -1;
    }
    return 0;
}

static int checkLivenessBox(int l1, int r1, int t1, int b1,
                            int l2, int r2, int t2, int b2) {
    // printf("l1 %d, t1 %d, r1 %d, b1 %d, l2 %d, t2 %d, r2 %d, b2 %d\n", l1, t1, r1, b1, l2, t2, r2, b2);
    if (abs(l1 - l2) < 120 && abs(r1 - r2) < 120 && abs(t1 - t2) < 50 && abs(b1 - b2) < 50) {
        return 1;
    }
    return 0;
}

static int checkBBox(retinaface_result face_src, retinaface_result* face_dst) {
    int ret = -1;
    for (int i = 0; i < face_src.count; i++) {
        int left = face_src.object[i].box.left;
        int top = face_src.object[i].box.top;
        int right = face_src.object[i].box.right;
        int bottom = face_src.object[i].box.bottom;
        if (checkFaceRegion(left, top, right, bottom) < 0) {
            if (i + 1 == face_src.count) {
                if (callbackBox) {
                    callbackBox(0, 0, 0, 0);
                }
            }
            continue;
        }
        if (callbackBox) {
            callbackBox(left, top, right, bottom);
        }
        ret = -2;
        face_dst->count = 1;
        face_dst->object[0] = face_src.object[i];
        do {
            pthread_mutex_lock(&g_liveness_lock);
            retinaface_result result = livenessResult;
            pthread_mutex_unlock(&g_liveness_lock);
            for (int j = 0; j < result.count; j++) {
                if (checkLivenessBox(left, right, top, bottom, result.object[j].box.left,
                                     result.object[j].box.right, result.object[j].box.top,
                                     result.object[j].box.bottom) > 0) {
                    ret = 0;
                    break;
                }
            }
            if (ret < 0) {
                retryLiveness++;
            }
        } while (ret < 0 && retryLiveness < 10);
        break;
    }
    return ret;
}

static void searchEmd(std::vector<float>& emd) {
    std::vector<float> cosin;
    employee_data data;
    data.name = "Unknown";

    float score = 0.0;
    if (g_face_index == 0) {
        if (callbackInfo) {
            callbackInfo(data, score, true);
        }
    }
    pthread_mutex_lock(&g_data_mutex);
    for (int i = 0; i < g_face_index; i++) {
        float a = facefeature.arcFace.cosineSimilarity(emd, employeeEmbeding[i]);
        cosin.push_back(a);
    }
    pthread_mutex_unlock(&g_data_mutex);

    auto max_cosin = std::max_element(cosin.begin(), cosin.end());
    if (max_cosin != cosin.end()) {
        score = *max_cosin;
        if (score > 0.5) {
            int index = std::distance(cosin.begin(), max_cosin);
            pthread_mutex_lock(&g_data_mutex);
            data.name = employeeName[index];
            data.email = employeeEmail[index];
            data.id = employeeId[index];
            pthread_mutex_unlock(&g_data_mutex);
        }
        if (data.name == "Unknown") {
            retryFeature++;
            if (retryFeature > 10) {
                goto result;
            }
            return;
        }
    result:
        if (callbackInfo) {
            // printf("Score: %.2f\n", score);
            callbackInfo(data, score, true);
        }
    }
    retryFeature = 0;
}

void* detectThread(void* arg) {
    face_buf* buf;
    int ret = 0;
    while (true) {
        if (buf) {
            pthread_mutex_lock(&g_det_lock);
            g_det_free.push_back(buf);
            pthread_mutex_unlock(&g_det_lock);
        }
        buf = NULL;
        pthread_mutex_lock(&g_det_lock);
        if (g_det_ready.empty()) {
            pthread_mutex_unlock(&g_det_lock);
            rockface_control_detect_wait();
            continue;
        }
        buf = g_det_ready.front();
        g_det_ready.pop_front();
        pthread_mutex_unlock(&g_det_lock);
        if (!buf) {
            continue;
        }
        if (faceDetect.faceDetectInfer(buf->buf, &buf->face) <= 0) {
            g_feature.id = 0;
            if (callbackBox) {
                callbackBox(0, 0, 0, 0);
            }
            continue;
        }
        retinaface_result face;
        ret = checkBBox(buf->face, &face);
        if (ret == -1) {
            continue;
        }
        if (ret == -2) {
            employee_data data;
            data.name = "User Fake";
            if (callbackInfo) {
                callbackInfo(data, 0.0, false);
            }
            continue;
        }
        if (!g_feature_flag) {
            continue;
        }
        if (g_feature.id == buf->id) {
            memcpy(&g_feature.face, &face, sizeof(retinaface_result));
            rockface_control_signal();
        } else if (g_feature.id < buf->id) {
            g_feature.id = 0;
        }
    }
}

void* featureThread(void* arg) {
    int timeout;
    retinaface_result face;
    std::vector<float> emd;
    while (true) {
        pthread_mutex_lock(&g_mutex);
        g_feature_flag = true;
        pthread_mutex_unlock(&g_mutex);
        timeout = rockface_control_wait();
        if (timeout == ETIMEDOUT) {
            continue;
        }
        memcpy(&face, &g_feature.face, sizeof(face));
        cv::Mat outImage = AlignFaceWithFivePoints(g_feature.buf, imgWidth, imgHeight, face);
        pthread_mutex_lock(&p_mutex);
        facefeature.faceFeatureInfer((void*)outImage.data, emd);
        pthread_mutex_unlock(&p_mutex);
        searchEmd(emd);
        callbackFace(g_feature.buf, RK_FORMAT_BGR_888, imgWidth, imgHeight,
                     face.object->box.left,
                     face.object->box.top,
                     face.object->box.right - face.object->box.left,
                     face.object->box.bottom - face.object->box.top);
    }
}

static void updateDatabase() {
    g_face_index = 0;
    int id;
    char full_name[NAME_SIZE];
    char email[EMAIL_SIZE];

    pthread_mutex_lock(&g_data_mutex);
    employeeEmbeding.clear();
    employeeEmail.clear();
    employeeId.clear();
    employeeName.clear();
    pthread_mutex_unlock(&g_data_mutex);
    memset(g_face_data, 0, DEFAULT_FACE_NUMBER * sum_size);

    g_face_index = database_get_data(g_face_data, DEFAULT_FACE_NUMBER, d_size,
                                     d_off, i_size, i_off, n_size,
                                     n_off, e_size, e_off);
    for (int i = 0; i < g_face_index; i++) {
        char* record = (char*)g_face_data + i * sum_size;
        float* embedding_ptr = (float*)(record + d_off);
        size_t num_floats = d_size / sizeof(float);
        std::vector<float> embedding(embedding_ptr, embedding_ptr + num_floats);
        pthread_mutex_lock(&g_data_mutex);
        employeeEmbeding.push_back(embedding);
        pthread_mutex_unlock(&g_data_mutex);

        memcpy(&id, record + i_off, i_size);
        pthread_mutex_lock(&g_data_mutex);
        employeeId.push_back(id);
        pthread_mutex_unlock(&g_data_mutex);

        memcpy(full_name, record + n_off, n_size);
        full_name[n_size - 1] = '\0';
        pthread_mutex_lock(&g_data_mutex);
        employeeName.push_back(std::string(full_name));
        pthread_mutex_unlock(&g_data_mutex);

        memcpy(email, record + e_off, e_size);
        email[e_size - 1] = '\0';
        pthread_mutex_lock(&g_data_mutex);
        employeeEmail.push_back(std::string(email));
        pthread_mutex_unlock(&g_data_mutex);
    }
}

void cloudDataCb(void* src_data, void* dst_data, int w, int h, int x_pad, int y_pad, float scale, employee_data employee, bool addUser) {
    if (!addUser) {
        char fullname[NAME_SIZE];
        if (database_is_emp_id_exist(employee.id, fullname, NAME_LEN)) {
            LOG_INFO(TAG, "Delete %s, ID %d", fullname, employee.id);
            database_delete_employee_id(employee.id, true);
        }
    } else {
        retinaface_result face;
        std::vector<float> emd;
        letterbox_t box;
        int ret;
        box.x_pad = x_pad;
        box.y_pad = y_pad;
        box.scale = scale;
        addUserDetect.setWidthHeight(w, h);
        addUserDetect.setLetterbox(box);
        int faceNum = addUserDetect.faceDetectInfer(dst_data, &face);
        if (faceNum > 0) {
            cv::Mat outImage = AlignFaceWithFivePoints(src_data, w, h, face);
            pthread_mutex_lock(&p_mutex);
            facefeature.faceFeatureInfer((void*)outImage.data, emd);
            pthread_mutex_unlock(&p_mutex);
            int id = database_get_user_name_id();
            ret = database_insert((void*)emd.data(), emd.size() * sizeof(float), employee.name.c_str(),
                                  employee.name.length(), id, employee.id,
                                  employee.email.c_str(), employee.email.length(), true);
            if (ret < 0) {
                LOG_ERROR(TAG, "Insert user %s ID [%d] to database failed", employee.name.c_str(), employee.id);
            } else {
                LOG_INFO(TAG, "Add %s, ID %d success", employee.name.c_str(), employee.id);
            }
        }
        // TODO: no face handle
    }
}

void cloudSyncCB() {
    updateDatabase();
    LOG_INFO(TAG, "Update employee done");
}

void* cloudGetThread(void* arg) {
    integrate.registerDataCb(&cloudDataCb);
    integrate.registerSyncCb(&cloudSyncCB);
    while (true) {
        integrate.getUpdate();
    }
    return nullptr;
}

void* cloudPostThread(void* arg) {
    bool shouldSend = false;
    static std::unordered_map<int, std::chrono::steady_clock::time_point> lastSentTimes;
    while (true) {
        pthread_mutex_lock(&attendance_mutex);
        while (attendanceQueue.empty()) {
            pthread_cond_wait(&attendance_cond, &attendance_mutex);
        }
        employee_data data = attendanceQueue.front();
        attendanceQueue.pop();
        pthread_mutex_unlock(&attendance_mutex);

        auto now = std::chrono::steady_clock::now();
        for (auto it = lastSentTimes.begin(); it != lastSentTimes.end();) {
            if (std::chrono::duration_cast<std::chrono::seconds>(now - it->second).count() >= 3) {
                it = lastSentTimes.erase(it);
            } else {
                ++it;
            }
        }
        auto it = lastSentTimes.find(data.id);
        if (it == lastSentTimes.end() ||
            std::chrono::duration_cast<std::chrono::seconds>(now - it->second).count() >= 3) {
            shouldSend = true;
            lastSentTimes[data.id] = now;
        }
        if (!shouldSend) {
            LOG_WARNING(TAG, "Skipped sending attendance for (fullname [%s], email [%s] due to 3-second restriction)",
                        data.name.c_str(), data.email.c_str());
            continue;
        }
        int ret = integrate.postAttendance(data);
        if (ret < 0) {
            LOG_ERROR(TAG, "Send attendance failed (fullname [%s], email [%s])", data.name.c_str(), data.email.c_str());
        } else {
            LOG_INFO(TAG, "Send attendance success (fullname [%s], email [%s])", data.name.c_str(), data.email.c_str());
        }
        shouldSend = false;
    }
    return nullptr;
}

void* tofReadThread(void* arg) {
    int distance = -1;
    int ret = tofInit("/dev/i2c-2", 0x29, 1);
    if (ret < 0) {
        LOG_ERROR(TAG, "Failed to initialize VL53L0X sensor");
        return nullptr;
    }
    sleep(2);
    while (true) {
        distance = tofReadDistance();
        if (distance < 0) {
            LOG_ERROR(TAG, "Failed to read distance");
            sleep(1);
            continue;
        }

        if (distance > 0 && distance < MAX_DISTANCE) {
            LOG_DEBUG(TAG, "TOF trigger [%d mm]", distance);
            if (usb_uvc_camera_ir_control(true) < 0) {
                usleep(300000);
                continue;
            }
            if (usb_uvc_camera_control(true) < 0) {
                usleep(300000);
                continue;
            }
            if (flashLedMode == 2) {
                flashLedControl(1);
            } else if (flashLedMode == 1) {
                flashTriggerAtMode = true;
            }
            if (callbackControl) {
                callbackControl(false);
            }
            while (distance < MAX_DISTANCE) {
                sleep(5);
                if ((distance = tofReadDistance()) <= 0) {
                    break;
                }
            }
            if (callbackControl) {
                callbackControl(true);
            }
            if (flashLedMode != 0) {
                flashLedControl(0);
            }
            usb_uvc_camera_control(false);
            usb_uvc_camera_ir_control(false);
            play_wav_stop_immediately();
            retryFeature = 0;
            retryLiveness = 0;
        }
        usleep(100000);
    }
    return nullptr;
}

int faceControlInit(int width, int height) {
    int ret;
    imgWidth = width;
    imgHeight = height;
    logger_enable_tag(logger, TAG);

    ret = addUserDetect.faceDetectInit(FACE_DETECT_MODEL_PATH, width, height);
    if (ret < 0) {
        LOG_ERROR(TAG, "Face detect for add user init fail");
        return -1;
    }
    ret = faceDetect.faceDetectInit(FACE_DETECT_MODEL_PATH, width, height);
    if (ret < 0) {
        LOG_ERROR(TAG, "Face detect main init fail");
        return -1;
    }

    ret = irDetect.faceDetectInit(FACE_DETECT_MODEL_PATH, width, height);
    if (ret < 0) {
        LOG_ERROR(TAG, "Face liveness detect init fail");
        return -1;
    }

    ret = facefeature.faceFeatureInit(FACE_FEATURE_MODEL_PATH);
    if (ret < 0) {
        LOG_ERROR(TAG, "Face feature init fail");
        return -1;
    }

    for (int i = 0; i < DET_BUF_NUM; i++) {
        if (rga_control_buffer_init(&g_detect[i].bo, &g_detect[i].fd, width, height, RGB_BPP))
            return -1;
        pthread_mutex_lock(&g_det_lock);
        g_det_free.push_back(&g_detect[i]);
        pthread_mutex_unlock(&g_det_lock);
    }
    if (rga_control_buffer_init(&g_liveness_bo, &g_liveness_fd, width, height, 12)) {
        return -1;
    }

    if (rga_control_buffer_init(&g_feature.bo, &g_feature.fd, imgWidth, imgHeight, RGB_BPP)) {
        return -1;
    }

    if (pthread_create(&g_detect_tid, NULL, detectThread, NULL)) {
        LOG_ERROR(TAG, "Create thread face detect error!");
        return -1;
    }

    if (pthread_create(&g_tid, NULL, featureThread, NULL)) {
        LOG_ERROR(TAG, "Create thread face feature error!");
        return -1;
    }

    g_face_data = calloc(DEFAULT_FACE_NUMBER, sum_size);
    if (!g_face_data) {
        LOG_ERROR(TAG, "Create thread face feature error!");
        return -1;
    }

    if (access(DATABASE_PATH, F_OK) == 0) {
        if (database_init()) {
            LOG_ERROR(TAG, "Database init fail!");
            return -1;
        }

        updateDatabase();
        database_exit();
    } else {
        LOG_WARNING(TAG, "Load face feature from %s fail", DATABASE_PATH);
    }
    if (database_init()) {
        LOG_ERROR(TAG, "Database init fail!");
        return -1;
    }

    if (pthread_create(&g_server_get, NULL, cloudGetThread, NULL)) {
        LOG_ERROR(TAG, "Create thread cloud get data error!");
        return -1;
    }

    if (pthread_create(&g_server_post, NULL, cloudPostThread, NULL)) {
        LOG_ERROR(TAG, "Create thread cloud post data error!");
        return -1;
    }

    if (pthread_create(&g_tof_read, NULL, tofReadThread, NULL)) {
        LOG_ERROR(TAG, "Create thread tof reading error!");
        return -1;
    }

    if (flashLedInit(97) < 0) {  // GPIO3_A1
        LOG_ERROR(TAG, "Flash led init error!");
        return -1;
    }

    if (play_wav_thread_init() < 0) {
        LOG_ERROR(TAG, "Play wav thread init error!");
        return -1;
    }

    return 0;
}

void faceControlExit() {
    addUserDetect.faceDetectExit();
    faceDetect.faceDetectExit();
    irDetect.faceDetectExit();
    facefeature.faceFeatureExit();
    for (int i = 0; i < DET_BUF_NUM; i++) {
        rga_control_buffer_deinit(&g_detect[i].bo, g_detect[i].fd);
    }
    rga_control_buffer_deinit(&g_feature.bo, g_feature.fd);
    rga_control_buffer_deinit(&g_liveness_bo, g_liveness_fd);
    flashLedDeinit();
    play_wav_thread_exit();
}

void registerPaintBox(void (*cb)(int, int, int, int)) {
    callbackBox = cb;
}

void registerPaintInfo(void (*cb)(employee_data, float, bool)) {
    callbackInfo = cb;
}

void registerPaintFace(void (*cb)(void* ptr, int fmt, int width, int height, int x, int y, int w, int h)) {
    callbackFace = cb;
}

void registerFaceControl(void (*cb)(bool)) {
    callbackControl = cb;
}

void setUVCParam(int width, int height, int* w_align, int* h_align, void (*cb)(void*, int, int, int, int, RgaSURF_FORMAT)) {
    set_usb_uvc_param(width, height, w_align, h_align, cb);
}

void setUVCIrParam(int width, int height, int* w_align, int* h_align, void (*cb)(void*, int, int, int, int, RgaSURF_FORMAT)) {
    set_usb_ir_uvc_param(width, height, w_align, h_align, cb);
}

int uvcCameraInit() {
    return usb_uvc_camera_init();
}

int uvcCameraIRInit() {
    return usb_uvc_camera_ir_init();
}

void attendanceSet(employee_data data) {
    if (data.name == "Unknown") {
        play_wav_signal(AUTHORIZE_FAIL_WAV);
        return;
    } else if (data.name == "User Fake") {
        play_wav_signal(USER_FAKE_WAV);
        return;
    }

    play_wav_signal(WELCOME_WAV);
    pthread_mutex_lock(&attendance_mutex);
    attendanceQueue.push(data);
    pthread_cond_signal(&attendance_cond);
    pthread_mutex_unlock(&attendance_mutex);
}
