#ifndef POST_PROCESS_ARCFACE_H
#define POST_PROCESS_ARCFACE_H
#include <cmath>
#include <cstring>
#include <iostream>
#include <vector>

class ArcFace {
   private:
    std::vector<float> L2Normalize(const std::vector<float>& values);
    float deqntAffineToF32(int8_t qnt, int32_t zp, float scale);

   public:
    ArcFace(/* args */);
    ~ArcFace();
    /**
     * @brief
     *
     * @param embeddingTensor
     * @param size
     * @param qntZps
     * @param qntScales
     * @param embedding
     */
    void processArcface(int8_t* embeddingTensor, int32_t size, int32_t qntZps, float qntScales, std::vector<float>& embedding);

    /**
     * @brief
     *
     * @param a
     * @param b
     * @return float
     */
    float cosineSimilarity(const std::vector<float>& a, const std::vector<float>& b);
};

#endif
