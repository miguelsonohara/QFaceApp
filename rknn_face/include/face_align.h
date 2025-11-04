#ifndef FACE_ALIGH_H
#define FACE_ALIGH_H
#include <stdio.h>

#include <iostream>
#include <opencv2/core/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include "post_process_retinaface.h"

cv::Mat AlignFaceWithFivePoints(void* image, int w, int h, retinaface_result result);
#endif
