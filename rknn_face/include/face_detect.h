#ifndef FACE_DETECT_H
#define FACE_DETECT_H

#include <dlfcn.h>
#include <rga/RgaApi.h>
#include <rknn/rknn_api.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#include <iostream>

#include "post_process_retinaface.h"
class FaceDetect {
   private:
    rknn_context ctx;
    rknn_input inputs[1];
    rknn_input_output_num io_num;
    int imgWidth;
    int imgHeight;
    int channel;
    unsigned char* model;

    RetinaFace retinaFace;

   private:
    void dump_tensor_attr(rknn_tensor_attr* attr);
    unsigned char* load_data(FILE* fp, size_t ofst, size_t sz);
    unsigned char* load_model(const char* filename, int* model_size);
    void letterCreate();

   public:
    letterbox_t letter_box;
    int newWidth;
    int newHeight;
    int width;
    int height;

   public:
    FaceDetect(/* args */);
    ~FaceDetect();

    int faceDetectInit(const char* modelPath, int w, int h);
    void faceDetectExit();
    int faceDetectInfer(void* buf, retinaface_result* face);
    void setLetterbox(letterbox_t box);
    void setWidthHeight(int w, int h);
};

#endif
