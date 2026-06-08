#ifndef VDB_DISTANCE_H
#define VDB_DISTANCE_H

#include "vdb/types.h"
#include <memory>
#include <cmath>

namespace vdb {

class DistanceComputer {
public:
    virtual ~DistanceComputer() = default;

    // Float32 distances
    virtual float compute(const float* a, const float* b, size_t dim) const = 0;

    // Int8 distances (scalar quantized)
    virtual float compute_int8(const int8_t* a, const int8_t* b, size_t dim) const;

    // Binary distances (Hamming)
    virtual int compute_binary(const uint8_t* a, const uint8_t* b, size_t bytes) const;

    virtual DistanceMetric metric() const = 0;
};

// ----- L2 Distance -----
class L2Distance : public DistanceComputer {
public:
    float compute(const float* a, const float* b, size_t dim) const override;
    float compute_int8(const int8_t* a, const int8_t* b, size_t dim) const override;
    DistanceMetric metric() const override { return DistanceMetric::L2; }
};

// ----- Inner Product Distance -----
class IPDistance : public DistanceComputer {
public:
    float compute(const float* a, const float* b, size_t dim) const override;
    float compute_int8(const int8_t* a, const int8_t* b, size_t dim) const override;
    DistanceMetric metric() const override { return DistanceMetric::IP; }
};

// ----- Cosine Distance -----
class CosineDistance : public DistanceComputer {
public:
    float compute(const float* a, const float* b, size_t dim) const override;
    DistanceMetric metric() const override { return DistanceMetric::Cosine; }
};

// ----- Hamming Distance (for binary vectors) -----
class HammingDistance : public DistanceComputer {
public:
    float compute(const float*, const float*, size_t) const override {
        return 0.0f; // Not applicable for float
    }
    int compute_binary(const uint8_t* a, const uint8_t* b, size_t bytes) const override;
    DistanceMetric metric() const override { return DistanceMetric::Hamming; }
};

// Factory
std::unique_ptr<DistanceComputer> create_distance(DistanceMetric metric);

// Utility: normalize vector to unit length (for Cosine)
void normalize_vector(float* vec, size_t dim);

} // namespace vdb

#endif // VDB_DISTANCE_H
