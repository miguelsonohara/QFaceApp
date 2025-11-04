#ifndef FACE_CONTROL_H
#define FACE_CONTROL_H

#include <dlfcn.h>
#include <rga/RgaApi.h>
#include <rga/RgaUtils.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#include <iostream>

#include "employee_interface.h"

#define FACE_DETECT_MODEL_PATH "/etc/model/RetinaFace.rknn"
#define FACE_FEATURE_MODEL_PATH "/etc/model/ms1mv3_arcface_r34_rk3566_quantized.rknn"

int faceControlInit(int width, int height);
void faceControlExit();
void faceConvertDetect(void *buf, int id, RgaSURF_FORMAT fmt);
void faceConvertFeature(void *buf, int id, RgaSURF_FORMAT fmt);
void faceConvertLiveness(void *buf, int id, RgaSURF_FORMAT fmt);

void registerPaintBox(void (*cb)(int, int, int, int));
void registerPaintInfo(void (*cb)(employee_data, float, bool));
void registerPaintFace(void (*cb)(void *ptr, int fmt, int width, int height, int x, int y, int w, int h));
void registerFaceControl(void (*cb)(bool));
void attendanceSet(employee_data data);

void setUVCParam(int width, int height, int *w_align, int *h_align, void (*cb)(void *, int, int, int, int, RgaSURF_FORMAT));
void setUVCIrParam(int width, int height, int *w_align, int *h_align, void (*cb)(void *, int, int, int, int, RgaSURF_FORMAT));
int uvcCameraInit();
int uvcCameraIRInit();
#endif
