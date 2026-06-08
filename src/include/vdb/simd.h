#ifndef VDB_SIMD_H
#define VDB_SIMD_H

#include <cstdint>

namespace vdb {

enum class SimdLevel : uint8_t {
    Scalar,
    SSE42,
    AVX2,
    AVX512,
    NEON
};

SimdLevel detect_simd_level();
const char* simd_level_to_string(SimdLevel level);

} // namespace vdb

#endif
