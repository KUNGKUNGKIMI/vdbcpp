#ifdef __AVX512F__
#include "vdb/distance.h"
#include <immintrin.h>
#include <cmath>

namespace vdb {

namespace {

float avx512_l2(const float* a, const float* b, size_t dim) {
    __m512 sum = _mm512_setzero_ps();
    size_t i = 0;
    
    for (; i + 16 <= dim; i += 16) {
        __m512 va = _mm512_loadu_ps(a + i);
        __m512 vb = _mm512_loadu_ps(b + i);
        __m512 diff = _mm512_sub_ps(va, vb);
        sum = _mm512_fmadd_ps(diff, diff, sum);
    }
    
    float result = _mm512_reduce_add_ps(sum);
    
    for (; i < dim; ++i) {
        float d = a[i] - b[i];
        result += d * d;
    }
    
    return std::sqrt(result);
}

float avx512_ip(const float* a, const float* b, size_t dim) {
    __m512 sum = _mm512_setzero_ps();
    size_t i = 0;
    
    for (; i + 16 <= dim; i += 16) {
        __m512 va = _mm512_loadu_ps(a + i);
        __m512 vb = _mm512_loadu_ps(b + i);
        sum = _mm512_fmadd_ps(va, vb, sum);
    }
    
    float result = _mm512_reduce_add_ps(sum);
    
    for (; i < dim; ++i) {
        result += a[i] * b[i];
    }
    
    return -result;
}

} // anonymous namespace

} // namespace vdb
#endif // __AVX512F__
