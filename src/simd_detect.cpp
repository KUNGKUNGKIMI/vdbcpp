#include "vdb/simd.h"

namespace vdb {

SimdLevel detect_simd_level() {
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
    return SimdLevel::NEON;
#elif defined(__AVX512F__)
    #if defined(__GNUC__) || defined(__clang__)
    if (__builtin_cpu_supports("avx512f")) {
        return SimdLevel::AVX512;
    }
    #endif
    return SimdLevel::AVX512;
#elif defined(__AVX2__)
    #if defined(__GNUC__) || defined(__clang__)
    if (__builtin_cpu_supports("avx2")) {
        return SimdLevel::AVX2;
    }
    #endif
    return SimdLevel::AVX2;
#elif defined(__SSE4_2__)
    return SimdLevel::SSE42;
#else
    return SimdLevel::Scalar;
#endif
}

} // namespace vdb
