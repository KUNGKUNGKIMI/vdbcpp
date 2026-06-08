#ifdef __ARM_NEON
#include "vdb/distance.h"
#include <arm_neon.h>
#include <cmath>

namespace vdb {

namespace {

float neon_l2(const float* a, const float* b, size_t dim) {
    float32x4_t sum = vdupq_n_f32(0);
    size_t i = 0;
    
    for (; i + 4 <= dim; i += 4) {
        float32x4_t va = vld1q_f32(a + i);
        float32x4_t vb = vld1q_f32(b + i);
        float32x4_t diff = vsubq_f32(va, vb);
        sum = vfmaq_f32(sum, diff, diff);
    }
    
    float result = vaddvq_f32(sum);
    
    for (; i < dim; ++i) {
        float d = a[i] - b[i];
        result += d * d;
    }
    
    return std::sqrt(result);
}

float neon_ip(const float* a, const float* b, size_t dim) {
    float32x4_t sum = vdupq_n_f32(0);
    size_t i = 0;
    
    for (; i + 4 <= dim; i += 4) {
        float32x4_t va = vld1q_f32(a + i);
        float32x4_t vb = vld1q_f32(b + i);
        sum = vfmaq_f32(sum, va, vb);
    }
    
    float result = vaddvq_f32(sum);
    
    for (; i < dim; ++i) {
        result += a[i] * b[i];
    }
    
    return -result;
}

} // anonymous namespace

} // namespace vdb
#endif // __ARM_NEON
