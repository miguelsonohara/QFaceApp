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

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define QUEUE_SIZE 10

static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cond = PTHREAD_COND_INITIALIZER;
static bool g_flag = false;
static pthread_t g_tid;
static bool g_run;
static char g_queue[QUEUE_SIZE][256];
static int g_queue_head = 0;
static int g_queue_tail = 0;
static int g_queue_count = 0;

static void play_wav_wait(void) {
    pthread_mutex_lock(&g_mutex);
    while (g_queue_count == 0 && g_run)
        pthread_cond_wait(&g_cond, &g_mutex);
    pthread_mutex_unlock(&g_mutex);
}

void play_wav_signal(const char *name) {
    if (!name) {
        pthread_mutex_lock(&g_mutex);
        g_flag = true;
        pthread_cond_signal(&g_cond);
        pthread_mutex_unlock(&g_mutex);
        return;
    }

    pthread_mutex_lock(&g_mutex);
    if (g_queue_count < QUEUE_SIZE) {
        strncpy(g_queue[g_queue_head], name, sizeof(g_queue[0]) - 1);
        g_queue_head = (g_queue_head + 1) % QUEUE_SIZE;
        g_queue_count++;
        pthread_cond_signal(&g_cond);
    }
    pthread_mutex_unlock(&g_mutex);
}

void play_wav_stop_immediately() {
    pthread_mutex_lock(&g_mutex);
    g_queue_head = 0;
    g_queue_tail = 0;
    g_queue_count = 0;
    pthread_mutex_unlock(&g_mutex);
}

static void *play_wav_thread(void *arg) {
    char cmd[512];
    char filename[256];

    while (g_run) {
        play_wav_wait();
        if (!g_run)
            break;

        pthread_mutex_lock(&g_mutex);
        if (g_queue_count > 0) {
            strncpy(filename, g_queue[g_queue_tail], sizeof(filename));
            g_queue_tail = (g_queue_tail + 1) % QUEUE_SIZE;
            g_queue_count--;
        } else {
            pthread_mutex_unlock(&g_mutex);
            continue;
        }
        pthread_mutex_unlock(&g_mutex);

        snprintf(cmd, sizeof(cmd), "aplay %s --period-size=512 --buffer-size=2048 --start-delay=64000 2>/dev/null", filename);
        system(cmd);
    }

    pthread_exit(NULL);
}

int play_wav_thread_init(void) {
    g_run = true;
    g_queue_head = 0;
    g_queue_tail = 0;
    g_queue_count = 0;
    if (pthread_create(&g_tid, NULL, play_wav_thread, NULL)) {
        return -1;
    }
    return 0;
}

void play_wav_thread_exit(void) {
    g_run = false;
    play_wav_signal(NULL);
    if (g_tid) {
        pthread_join(g_tid, NULL);
        g_tid = 0;
    }
}
