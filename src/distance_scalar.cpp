#include "vdb/distance.h"
#include <cstring>
#include <algorithm>

namespace vdb {

float L2Distance::compute(const float* a, const float* b, size_t dim) const {
    float sum = 0.0f;
    for (size_t i = 0; i < dim; ++i) {
        float diff = a[i] - b[i];
        sum += diff * diff;
    }
    return std::sqrt(sum);
}

float L2Distance::compute_int8(const int8_t* a, const int8_t* b, size_t dim) const {
    float sum = 0.0f;
    for (size_t i = 0; i < dim; ++i) {
        float diff = static_cast<float>(a[i]) - static_cast<float>(b[i]);
        sum += diff * diff;
    }
    return std::sqrt(sum);
}

float IPDistance::compute(const float* a, const float* b, size_t dim) const {
    float sum = 0.0f;
    for (size_t i = 0; i < dim; ++i) {
        sum += a[i] * b[i];
    }
    return -sum;
}

float IPDistance::compute_int8(const int8_t* a, const int8_t* b, size_t dim) const {
    float sum = 0.0f;
    for (size_t i = 0; i < dim; ++i) {
        sum += static_cast<float>(a[i]) * static_cast<float>(b[i]);
    }
    return -sum;
}

float CosineDistance::compute(const float* a, const float* b, size_t dim) const {
    float dot = 0.0f, norm_a = 0.0f, norm_b = 0.0f;
    for (size_t i = 0; i < dim; ++i) {
        dot += a[i] * b[i];
        norm_a += a[i] * a[i];
        norm_b += b[i] * b[i];
    }
    float denom = std::sqrt(norm_a) * std::sqrt(norm_b);
    if (denom < 1e-10f) return 1.0f;
    return 1.0f - dot / denom;
}

int HammingDistance::compute_binary(const uint8_t* a, const uint8_t* b, size_t bytes) const {
    int dist = 0;
    for (size_t i = 0; i < bytes; ++i) {
        uint8_t x = a[i] ^ b[i];
        dist += __builtin_popcount(x);
    }
    return dist;
}

float DistanceComputer::compute_int8(const int8_t* a, const int8_t* b, size_t dim) const {
    float sum = 0.0f;
    for (size_t i = 0; i < dim; ++i) {
        float diff = static_cast<float>(a[i]) - static_cast<float>(b[i]);
        sum += diff * diff;
    }
    return std::sqrt(sum);
}

int DistanceComputer::compute_binary(const uint8_t* a, const uint8_t* b, size_t bytes) const {
    int dist = 0;
    for (size_t i = 0; i < bytes; ++i) {
        uint8_t x = a[i] ^ b[i];
        dist += __builtin_popcount(x);
    }
    return dist;
}

std::unique_ptr<DistanceComputer> create_distance(DistanceMetric metric) {
    switch (metric) {
        case DistanceMetric::L2:      return std::make_unique<L2Distance>();
        case DistanceMetric::IP:      return std::make_unique<IPDistance>();
        case DistanceMetric::Cosine:  return std::make_unique<CosineDistance>();
        case DistanceMetric::Hamming: return std::make_unique<HammingDistance>();
    }
    return nullptr;
}

void normalize_vector(float* vec, size_t dim) {
    float norm = 0.0f;
    for (size_t i = 0; i < dim; ++i) {
        norm += vec[i] * vec[i];
    }
    norm = std::sqrt(norm);
    if (norm > 1e-10f) {
        float inv = 1.0f / norm;
        for (size_t i = 0; i < dim; ++i) {
            vec[i] *= inv;
        }
    }
}

} // namespace vdb
