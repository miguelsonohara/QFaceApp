/*
 * Copyright (C) 2019 Rockchip Electronics Co., Ltd.
 * author: Zhihua Wang, hogan.wang@rock-chips.com
 *
 * This software is available to you under a choice of one of two
 * licenses.  You may choose to be licensed under the terms of the GNU
 * General Public License (GPL), available from the file
 * COPYING in the main directory of this source tree, or the
 * OpenIB.org BSD license below:
 *
 *     Redistribution and use in source and binary forms, with or
 *     without modification, are permitted provided that the following
 *     conditions are met:
 *
 *      - Redistributions of source code must retain the above
 *        copyright notice, this list of conditions and the following
 *        disclaimer.
 *
 *      - Redistributions in binary form must reproduce the above
 *        copyright notice, this list of conditions and the following
 *        disclaimer in the documentation and/or other materials
 *        provided with the distribution.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS
 * BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
 * ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#include "usb_camera_uvc.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <linux/videodev2.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#define CAMERA_NUM 25
#define BUFFER_COUNT 4

struct map_buffer {
    void *start;
    size_t length;
};

static int g_fd = -1;
static struct map_buffer g_map_buf[BUFFER_COUNT] = {0};
static int g_width, g_height;
static bool g_run;
static pthread_t g_th;
static struct vpu_decode g_decode;
static bo_t g_dec_bo;
static int g_dec_fd = -1;

static bool g_usb_en;
static int g_usb_width;
static int g_usb_height;
// static display_callback g_display_cb = NULL;
static void (*cameraBufCb)(void *, int, int, int, int, RgaSURF_FORMAT);
static pthread_mutex_t g_display_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_control_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_control_cond = PTHREAD_COND_INITIALIZER;
static bool g_streaming = true;
static int g_rotation = HAL_TRANSFORM_ROT_90;
static const char *cameraType = "usb";

void set_usb_rotation(int angle) {
    if (angle == 90)
        g_rotation = HAL_TRANSFORM_ROT_90;
    else if (angle == 270)
        g_rotation = HAL_TRANSFORM_ROT_270;
}

// void set_usb_display(display_callback cb) {
//     pthread_mutex_lock(&g_display_lock);
//     g_display_cb = cb;
//     pthread_mutex_unlock(&g_display_lock);
// }

// void set_usb_param(int width, int height, display_callback cb) {
//     g_usb_en = true;
//     g_usb_width = width;
//     g_usb_height = height;
//     set_usb_display(cb);
// }

void set_usb_uvc_param(int width, int height, int *w_align, int *h_align, void (*cb)(void *, int, int, int, int, RgaSURF_FORMAT)) {
    g_usb_en = true;
    cameraBufCb = cb;
    g_usb_width = width;
    g_usb_height = height;
    g_width = MPP_ALIGN(width, 16);
    g_height = MPP_ALIGN(height, 16);
    *w_align = g_width;
    *h_align = g_height;
}

static int qbuf(int fd, struct v4l2_buffer *buf) {
    int ret;

    ret = ioctl(fd, VIDIOC_QBUF, buf);
    if (ret < 0) {
        perror("VIDIOC_QBUF");
        return -1;
    }
    return 0;
}

static int dqbuf(int fd, struct v4l2_buffer *buf) {
    int ret;

    ret = ioctl(fd, VIDIOC_DQBUF, buf);
    if (ret < 0) {
        perror("VIDIOC_DQBUF");
        return -1;
    }
    return 0;
}

static int stream_off(int fd) {
    int ret;
    enum v4l2_buf_type type;

    memset(&type, 0, sizeof(type));
    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ret = ioctl(fd, VIDIOC_STREAMOFF, &type);
    if (ret < 0) {
        perror("VIDIOC_STREAMOFF");
        return -1;
    }
    return 0;
}

static int stream_on(int fd) {
    int ret;
    enum v4l2_buf_type type;

    memset(&type, 0, sizeof(type));
    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ret = ioctl(fd, VIDIOC_STREAMON, &type);
    if (ret < 0) {
        perror("VIDIOC_STREAMON");
        return -1;
    }
    return 0;
}

static void free_bufs(struct map_buffer *map_buf) {
    int i;

    for (i = 0; i < BUFFER_COUNT; i++) {
        if (map_buf[i].start) {
            munmap(map_buf[i].start, map_buf[i].length);
            map_buf[i].start = NULL;
        }
    }
}

static int req_bufs(int fd, struct map_buffer *map_buf) {
    int i;
    int ret;
    struct v4l2_requestbuffers reqbuf;

    memset(&reqbuf, 0, sizeof(reqbuf));
    reqbuf.count = BUFFER_COUNT;
    reqbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    reqbuf.memory = V4L2_MEMORY_MMAP;
    ret = ioctl(fd, VIDIOC_REQBUFS, &reqbuf);
    if (ret < 0) {
        perror("VIDIOC_REQBUFS");
        return -1;
    }
    for (i = 0; i < reqbuf.count; i++) {
        struct v4l2_buffer buf;
        memset(&buf, 0, sizeof(buf));
        buf.index = i;
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        ret = ioctl(fd, VIDIOC_QUERYBUF, &buf);
        if (ret < 0) {
            perror("VIDIOC_QUERYBUF");
            return -1;
        }
        map_buf[i].length = buf.length;
        map_buf[i].start = (char *)mmap(0, buf.length, PROT_READ | PROT_WRITE,
                                        MAP_SHARED, fd, buf.m.offset);
        if (map_buf[i].start == MAP_FAILED) {
            perror("mmap");
            return -1;
        }
        ret = ioctl(fd, VIDIOC_QBUF, &buf);
        if (ret < 0) {
            perror("VIDIOC_QBUF");
            return -1;
        }
    }
    return 0;
}

static int set_fmt(int fd, int *width, int *height) {
    int ret;
    struct v4l2_format fmt;

    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = *width;
    fmt.fmt.pix.height = *height;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_MJPEG;
    fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;
    ret = ioctl(fd, VIDIOC_S_FMT, &fmt);
    if (ret < 0) {
        perror("VIDIOC_S_FMT");
        return -1;
    }

    ret = ioctl(fd, VIDIOC_G_FMT, &fmt);
    if (ret < 0) {
        perror("VIDIOC_G_FMT");
        return -1;
    }
    *width = fmt.fmt.pix.width;
    *height = fmt.fmt.pix.height;
    printf("%s: %dx%d\n", __func__, *width, *height);
    return 0;
}

static int querycap(int fd, char *type) {
    struct v4l2_capability cap;
    memset(&cap, 0, sizeof(cap));
    if (ioctl(fd, VIDIOC_QUERYCAP, &cap)) {
        perror("VIDIOC_QUERYCAP");
        return -1;
    }
    if (!strstr((const char *)cap.bus_info, cameraType))
        return -1;
    if (!strstr((const char *)cap.card, type))
        return -1;
    return 0;
}

static int open_usb_camera(void) {
    int i;
    struct stat st;
    char name[32];
    int fd;

    for (i = 0; i < CAMERA_NUM; i++) {
        snprintf(name, sizeof(name), "/dev/video%d", i);
        if (stat(name, &st) == -1)
            continue;
        fd = open(name, O_RDWR, 0);
        if (fd < 0)
            continue;
        if (!querycap(fd, "USB")) {
            printf("%s: %s\n", __func__, name);
            return fd;
        }
        close(fd);
    }
    return -1;
}

static void *process(void *arg) {
    struct v4l2_buffer buf;
    rga_info_t src, dst;
    int id = 0;
    RgaSURF_FORMAT fmt;
    int ret = 0;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    while (g_run) {
        pthread_mutex_lock(&g_control_lock);
        if (!g_streaming) {
            stream_off(g_fd);
            free_bufs(g_map_buf);
        }
        while (!g_streaming && g_run) {
            pthread_cond_wait(&g_control_cond, &g_control_lock);
        }
        pthread_mutex_unlock(&g_control_lock);

        id++;
        if (dqbuf(g_fd, &buf)) {
            usleep(1000);
            continue;
        }

        ret = vpu_decode_jpeg_doing(&g_decode, g_map_buf[buf.index].start, buf.bytesused,
                                    g_dec_fd, g_dec_bo.ptr);
        if (ret != -1) {
            fmt = (g_decode.fmt == MPP_FMT_YUV422SP ? RK_FORMAT_YCbCr_422_SP : RK_FORMAT_YCbCr_420_SP);
            pthread_mutex_lock(&g_display_lock);
            if (cameraBufCb) {
                cameraBufCb(g_dec_bo.ptr, 0, g_width, g_height, id, fmt);
            }
            pthread_mutex_unlock(&g_display_lock);
        }
        if (qbuf(g_fd, &buf)) {
            usleep(1000);
        }
    }

    pthread_exit(NULL);
}

int usb_uvc_camera_control(bool enable) {
    if (!g_usb_en) {
        printf("%s: USB camera not enabled\n", __func__);
        return -1;
    }

    pthread_mutex_lock(&g_control_lock);
    if (enable == g_streaming) {
        printf("%s: Camera already in %s state\n", __func__, enable ? "running" : "paused");
        pthread_mutex_unlock(&g_control_lock);
        return 0;
    }

    g_streaming = enable;
    if (enable) {
        if (req_bufs(g_fd, g_map_buf)) {
            printf("%s: %d exit!\n", __func__, __LINE__);
            pthread_mutex_unlock(&g_control_lock);
            return -1;
        }
        if (stream_on(g_fd)) {
            printf("%s: Failed to resume camera stream\n", __func__);
            pthread_mutex_unlock(&g_control_lock);
            return -1;
        }
        pthread_cond_signal(&g_control_cond);
        printf("%s: Camera resumed\n", __func__);
    } else {
        printf("%s: Camera paused\n", __func__);
    }
    pthread_mutex_unlock(&g_control_lock);
    return 0;
}

int usb_uvc_camera_init() {
    int width = g_usb_width;
    int height = g_usb_height;
    if (!g_usb_en)
        return 0;

    g_fd = open_usb_camera();
    if (g_fd < 0) {
        printf("%s: %d exit!\n", __func__, __LINE__);
        return -1;
    }
    if (set_fmt(g_fd, &width, &height)) {
        printf("%s: %d exit!\n", __func__, __LINE__);
        return -1;
    }
    if (req_bufs(g_fd, g_map_buf)) {
        printf("%s: %d exit!\n", __func__, __LINE__);
        return -1;
    }
    if (stream_on(g_fd)) {
        printf("%s: %d exit!\n", __func__, __LINE__);
        return -1;
    }

    if (rga_control_buffer_init(&g_dec_bo, &g_dec_fd, g_width, g_height, 16)) {
        printf("%s: %d exit!\n", __func__, __LINE__);
        return -1;
    }

    if (vpu_decode_jpeg_init(&g_decode, width, height)) {
        printf("%s: %d exit!\n", __func__, __LINE__);
        return -1;
    }

    g_run = true;
    g_streaming = false;
    if (pthread_create(&g_th, NULL, process, NULL)) {
        printf("%s: %d exit!\n", __func__, __LINE__);
        return -1;
    }
    return 0;
}

void usb_uvc_camera_exit(void) {
    if (!g_usb_en)
        return;

    pthread_mutex_lock(&g_control_lock);
    g_run = false;
    g_streaming = false;
    pthread_cond_signal(&g_control_cond);
    pthread_mutex_unlock(&g_control_lock);

    stream_off(g_fd);
    free_bufs(g_map_buf);
    close(g_fd);

    if (g_th) {
        pthread_join(g_th, NULL);
        g_th = 0;
    }
    vpu_decode_jpeg_done(&g_decode);
    rga_control_buffer_deinit(&g_dec_bo, g_dec_fd);

    pthread_mutex_destroy(&g_display_lock);
    pthread_mutex_destroy(&g_control_lock);
    pthread_cond_destroy(&g_control_cond);
}
