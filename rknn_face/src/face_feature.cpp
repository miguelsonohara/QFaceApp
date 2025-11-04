#include "face_feature.h"

#include "logger.h"

#define TAG "face_detect"

static Logger* logger = get_logger();

static rknn_context ctx;
static rknn_input inputs[1];
static rknn_input_output_num io_num;
static rknn_tensor_attr output_attrs[1];
static int channel = 3;
static int width = 0;
static int height = 0;
static unsigned char* model;

FaceFeature::FaceFeature(/* args */) {
    channel = 3;
    width = 0;
    height = 0;
}

FaceFeature::~FaceFeature() {
}

#ifdef FEATURE_DUMP
void FaceFeature::dumpTensorAttr(rknn_tensor_attr* attr) {
    printf(
        "  index=%d, name=%s, n_dims=%d, dims=[%d, %d, %d, %d], n_elems=%d, size=%d, fmt=%s, type=%s, qnt_type=%s, "
        "zp=%d, scale=%f\n",
        attr->index, attr->name, attr->n_dims, attr->dims[0], attr->dims[1], attr->dims[2], attr->dims[3],
        attr->n_elems, attr->size, get_format_string(attr->fmt), get_type_string(attr->type),
        get_qnt_type_string(attr->qnt_type), attr->zp, attr->scale);
}
#endif
unsigned char* FaceFeature::loadData(FILE* fp, size_t ofst, size_t sz) {
    unsigned char* data;
    int ret;

    data = NULL;

    if (NULL == fp) {
        return NULL;
    }

    ret = fseek(fp, ofst, SEEK_SET);
    if (ret != 0) {
        LOG_ERROR(TAG, "Blob seek failure !");
        return NULL;
    }

    data = (unsigned char*)malloc(sz);
    if (data == NULL) {
        LOG_ERROR(TAG, "Buffer malloc failure !");
        return NULL;
    }
    ret = fread(data, 1, sz, fp);
    return data;
}

unsigned char* FaceFeature::loadModel(const char* filename, int* modelSize) {
    FILE* fp;
    unsigned char* data;

    fp = fopen(filename, "rb");
    if (NULL == fp) {
        LOG_ERROR(TAG, "Open file %s failed !", filename);
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    int size = ftell(fp);

    data = loadData(fp, 0, size);

    fclose(fp);

    *modelSize = size;
    return data;
}

int FaceFeature::faceFeatureInit(const char* modelPath) {
    int modelSize = 0;
    rknn_sdk_version version;

    logger_enable_tag(logger, TAG);

    model = loadModel(modelPath, &modelSize);
    int ret = rknn_init(&ctx, model, modelSize, 0, NULL);
    if (ret < 0) {
        LOG_ERROR(TAG, "rknn_init error ret=%d", ret);
        return -1;
    }

    ret = rknn_query(ctx, RKNN_QUERY_SDK_VERSION, &version, sizeof(rknn_sdk_version));
    if (ret < 0) {
        LOG_ERROR(TAG, "rknn_query error ret=%d", ret);
        return -1;
    }
    LOG_INFO(TAG, "sdk version: %s driver version: %s", version.api_version, version.drv_version);

    ret = rknn_query(ctx, RKNN_QUERY_IN_OUT_NUM, &io_num, sizeof(io_num));
    if (ret < 0) {
        LOG_ERROR(TAG, "rknn_query error ret=%d", ret);
        return -1;
    }
    LOG_INFO(TAG, "model input num: %d, output num: %d", io_num.n_input, io_num.n_output);

    rknn_tensor_attr input_attrs[io_num.n_input];
    memset(input_attrs, 0, sizeof(input_attrs));
    for (int i = 0; i < io_num.n_input; i++) {
        input_attrs[i].index = i;
        ret = rknn_query(ctx, RKNN_QUERY_INPUT_ATTR, &(input_attrs[i]), sizeof(rknn_tensor_attr));
        if (ret < 0) {
            LOG_ERROR(TAG, "rknn_query error ret=%d", ret);
            return -1;
        }
#ifdef FEATURE_DUMP
        dumpTensorAttr(&(input_attrs[i]));
#endif
    }

    // rknn_tensor_attr output_attrs[io_num.n_output];
    memset(output_attrs, 0, sizeof(output_attrs));
    for (int i = 0; i < io_num.n_output; i++) {
        output_attrs[i].index = i;
        ret = rknn_query(ctx, RKNN_QUERY_OUTPUT_ATTR, &(output_attrs[i]), sizeof(rknn_tensor_attr));
#ifdef FEATURE_DUMP
        dumpTensorAttr(&(output_attrs[i]));
#endif
    }

    if (input_attrs[0].fmt == RKNN_TENSOR_NCHW) {
        LOG_INFO(TAG, "Model is NCHW input fmt");
        channel = input_attrs[0].dims[1];
        height = input_attrs[0].dims[2];
        width = input_attrs[0].dims[3];
    } else {
        LOG_INFO(TAG, "Model is NHWC input fmt");
        height = input_attrs[0].dims[1];
        width = input_attrs[0].dims[2];
        channel = input_attrs[0].dims[3];
    }

    LOG_INFO(TAG, "Model input height=%d, width=%d, channel=%d", height, width, channel);

    memset(inputs, 0, sizeof(inputs));
    inputs[0].index = 0;
    inputs[0].type = RKNN_TENSOR_UINT8;
    inputs[0].size = width * height * channel;
    inputs[0].fmt = RKNN_TENSOR_NHWC;
    inputs[0].pass_through = 0;

    return 0;
}

void FaceFeature::faceFeatureExit() {
    if (model) {
        free(model);
    }
    rknn_destroy(ctx);
}

void FaceFeature::faceFeatureInfer(void* buf, std::vector<float>& emd) {
    inputs[0].buf = buf;
    rknn_inputs_set(ctx, io_num.n_input, inputs);

    rknn_output outputs[io_num.n_output];
    memset(outputs, 0, sizeof(outputs));
    for (int i = 0; i < io_num.n_output; i++) {
        outputs[i].want_float = 0;
    }

    int ret = rknn_run(ctx, NULL);
    ret = rknn_outputs_get(ctx, io_num.n_output, outputs, NULL);
    // int64_t elapse_us = getCurrentTimeUs() - start_us;
    // printf("Elapse Time = %.2fms, FPS = %.2f\n", elapse_us / 1000.f, 1000.f * 1000.f / elapse_us);
    // post process
    std::vector<float> embedding;
    std::vector<float> out_scales;
    std::vector<int32_t> out_zps;
    for (int i = 0; i < io_num.n_output; ++i) {
        out_scales.push_back(output_attrs[i].scale);
        out_zps.push_back(output_attrs[i].zp);
    }
    arcFace.processArcface((int8_t*)outputs[0].buf, outputs[0].size, out_zps[0], out_scales[0], embedding);
    ret = rknn_outputs_release(ctx, io_num.n_output, outputs);
    emd = embedding;
}
