#include "post_process_arcface.h"

ArcFace::ArcFace(/* args */) {
}

ArcFace::~ArcFace() {
}

float ArcFace::deqntAffineToF32(int8_t qnt, int32_t zp, float scale) {
    return ((float)qnt - (float)zp) * scale;
}

std::vector<float> ArcFace::L2Normalize(const std::vector<float>& values) {
    size_t num_val = values.size();
    if (num_val == 0) {
        return {};
    }
    std::vector<float> norm;
    float l2_sum_val = 0.f;
    for (size_t i = 0; i < num_val; ++i) {
        l2_sum_val += (values[i] * values[i]);
    }
    float l2_sum_sqrt = std::sqrt(l2_sum_val);
    norm.resize(num_val);
    for (size_t i = 0; i < num_val; ++i) {
        norm[i] = values[i] / l2_sum_sqrt;
    }
    return norm;
}

void ArcFace::processArcface(int8_t* embeddingTensor, int32_t size, int32_t qntZps, float qntScales, std::vector<float>& embedding) {
    std::vector<int8_t> embeddingInt;
    embeddingInt.resize(size);
    std::memcpy(embeddingInt.data(), embeddingTensor, size);
    for (int8_t i : embeddingInt) {
        embedding.push_back(deqntAffineToF32(i, qntZps, qntScales));
    }
    embeddingInt.clear();
}

float ArcFace::cosineSimilarity(const std::vector<float>& a, const std::vector<float>& b) {
    size_t num_val = a.size();
    auto norm_a = L2Normalize(a);
    auto norm_b = L2Normalize(b);
    float mul_a = 0.f, mul_b = 0.f, mul_ab = 0.f;
    for (size_t i = 0; i < num_val; ++i) {
        mul_a += (norm_a[i] * norm_a[i]);
        mul_b += (norm_b[i] * norm_b[i]);
        mul_ab += (norm_a[i] * norm_b[i]);
    }
    return (mul_ab / (std::sqrt(mul_a) * std::sqrt(mul_b)));
}
