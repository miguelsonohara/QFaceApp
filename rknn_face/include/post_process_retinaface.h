#ifndef POST_PROCESS_RETINAFACE_H
#define POST_PROCESS_RETINAFACE_H

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <vector>

#include "rknn_box_priors.h"

#define NMS_THRESHOLD 0.4
#define CONF_THRESHOLD 0.5
#define VIS_THRESHOLD 0.8
#define FACE_DETECT_MAX 128

typedef struct {
    int x_pad;
    int y_pad;
    float scale;
} letterbox_t;

typedef struct box_rect_t {
    int left;    ///< Most left coordinate
    int top;     ///< Most top coordinate
    int right;   ///< Most right coordinate
    int bottom;  ///< Most bottom coordinate
} box_rect_t;

typedef struct ponit_t {
    int x;
    int y;
} ponit_t;

typedef struct retinaface_object_t {
    int cls;
    box_rect_t box;
    float score;
    ponit_t ponit[5];
} retinaface_object_t;

typedef struct {
    int count;
    retinaface_object_t object[FACE_DETECT_MAX];
} retinaface_result;

class RetinaFace {
   private:
    const float (*prior_ptr)[4];
    int num_priors;

   private:
    int clamp(int x, int min, int max);
    float calculateOverlap(float xmin0, float ymin0,
                           float xmax0, float ymax0,
                           float xmin1, float ymin1,
                           float xmax1, float ymax1);
    int nms(int validCount, float *outputLocations, int order[],
            float threshold, int width, int height);
    int quickSortIndiceInverse(float *input, int left, int right, int *indices);
    int filterValidResult(float *scores, float *loc, float *landms,
                          const float boxPriors[][4], int model_in_h, int model_in_w,
                          int filter_indice[], float *props, float threshold, const int num_results);

   public:
    RetinaFace(/* args */);
    ~RetinaFace();

    /**
     * @brief
     *
     * @param inputSize
     */
    void retinaInit(int inputSize);

    /**
     * @brief
     *
     * @param model_height
     * @param model_width
     * @param image_width
     * @param image_height
     * @param location
     * @param scores
     * @param landms
     * @param result
     * @param letter_box
     */
    void process(int model_height, int model_width, int image_width, int image_height,
                 float *location, float *scores, float *landms, retinaface_result *result, letterbox_t *letter_box);
};

#endif
