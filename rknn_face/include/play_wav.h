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
#ifndef __PLAY_WAV_H__
#define __PLAY_WAV_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

#define AUTHORIZE_FAIL_WAV "/etc/wav/authorize_fail.wav"
#define USER_FAKE_WAV "/etc/wav/user_fake.wav"
#define WELCOME_WAV "/etc/wav/welcome.wav"

/**
 * @brief Add a WAV file to the playback queue
 *
 * @param name Path to the WAV file to be played. If NULL, signals the thread to wake up.
 */
void play_wav_signal(const char *name);

/**
 * @brief Immediately stop all audio playback and clear the queue
 *
 * This function stops any currently playing aplay processes and clears
 * all pending files from the playback queue.
 */
void play_wav_stop_immediately(void);

/**
 * @brief Initialize the audio playback thread
 *
 * Initializes the queue and creates the playback thread.
 *
 * @return int 0 on success, -1 on failure
 */
int play_wav_thread_init(void);

/**
 * @brief Clean up and exit the audio playback thread
 *
 * Stops the playback thread, clears the queue, and performs cleanup.
 */
void play_wav_thread_exit(void);

#ifdef __cplusplus
}
#endif

#endif
