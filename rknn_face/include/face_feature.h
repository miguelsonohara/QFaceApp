#ifndef FACE_FEATURE_H
#define FACE_FEATURE_H
#include <dlfcn.h>
#include <rga/RgaApi.h>
// #include <rga/RgaUtils.h>
#include <rknn/rknn_api.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#include <algorithm>
#include <iostream>

#include "post_process_arcface.h"
#include "rga_control.h"

class FaceFeature {
   private:
    rknn_context ctx;
    rknn_input inputs[1];
    rknn_input_output_num io_num;
    rknn_tensor_attr output_attrs[1];
    int channel;
    int width;
    int height;
    unsigned char* model;

   private:
    void dumpTensorAttr(rknn_tensor_attr* attr);
    unsigned char* loadData(FILE* fp, size_t ofst, size_t sz);
    unsigned char* loadModel(const char* filename, int* modelSize);

   public:
    ArcFace arcFace;

   public:
    FaceFeature(/* args */);
    ~FaceFeature();
    int faceFeatureInit(const char* modelPath);
    void faceFeatureExit();

    void faceFeatureInfer(void* buf, std::vector<float>& emd);
};

#endif
