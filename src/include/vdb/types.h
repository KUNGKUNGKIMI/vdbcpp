#ifndef VDB_TYPES_H
#define VDB_TYPES_H

#include <cstdint>
#include <cstddef>
#include <string>
#include <stdexcept>

namespace vdb {

// ============================================================
// ID type
// ============================================================
using idx_t = int64_t;

// ============================================================
// Status codes
// ============================================================
enum class Status : int {
    Success = 0,
    Error = -1,
    InvalidArgument = -2,
    OutOfMemory = -3,
    NotFound = -4,
    AlreadyExists = -5,
    Corrupted = -6,
    NotSupported = -7,
    IOError = -8,
    DimensionMismatch = -9,
    Full = -10,
};

inline const char* status_to_string(Status s) {
    switch (s) {
        case Status::Success: return "Success";
        case Status::Error: return "Error";
        case Status::InvalidArgument: return "InvalidArgument";
        case Status::OutOfMemory: return "OutOfMemory";
        case Status::NotFound: return "NotFound";
        case Status::AlreadyExists: return "AlreadyExists";
        case Status::Corrupted: return "Corrupted";
        case Status::NotSupported: return "NotSupported";
        case Status::IOError: return "IOError";
        case Status::DimensionMismatch: return "DimensionMismatch";
        case Status::Full: return "Full";
    }
    return "Unknown";
}

// ============================================================
// Storage type (vector data type)
// ============================================================
enum class StorageType : uint8_t {
    Float32 = 0,
    Int8 = 1,
    Binary = 2,
};

inline const char* storage_type_to_string(StorageType t) {
    switch (t) {
        case StorageType::Float32: return "float32";
        case StorageType::Int8: return "int8";
        case StorageType::Binary: return "binary";
    }
    return "unknown";
}

// ============================================================
// Distance metric
// ============================================================
enum class DistanceMetric : uint8_t {
    L2 = 0,
    IP = 1,
    Cosine = 2,
    Hamming = 3,
};

inline const char* metric_to_string(DistanceMetric m) {
    switch (m) {
        case DistanceMetric::L2: return "L2";
        case DistanceMetric::IP: return "IP";
        case DistanceMetric::Cosine: return "Cosine";
        case DistanceMetric::Hamming: return "Hamming";
    }
    return "unknown";
}

// ============================================================
// Constants
// ============================================================
constexpr size_t kMaxDimension = 1024;
constexpr size_t kMaxM = 128;
constexpr size_t kAlignBytes = 64;  // cache line alignment

// ============================================================
// Index configuration
// ============================================================
struct IndexConfig {
    StorageType storage_type = StorageType::Float32;
    DistanceMetric metric = DistanceMetric::L2;
    size_t dimension = 128;
    size_t M = 16;
    size_t ef_construction = 200;
    size_t ef_search = 100;
    size_t max_elements = 1000000;
    bool enable_wal = true;

    // Validation
    Status validate() const {
        if (dimension == 0 || dimension > kMaxDimension) {
            return Status::InvalidArgument;  // "dimension out of range"
        }
        if (M == 0 || M > kMaxM) {
            return Status::InvalidArgument;  // "M out of range"
        }
        if (ef_construction == 0) {
            return Status::InvalidArgument;  // "ef_construction must be > 0"
        }
        if (ef_search == 0) {
            return Status::InvalidArgument;  // "ef_search must be > 0"
        }
        if (max_elements == 0) {
            return Status::InvalidArgument;  // "max_elements must be > 0"
        }
        return Status::Success;
    }
};

// ============================================================
// Index statistics
// ============================================================
struct IndexStats {
    size_t num_vectors = 0;
    size_t num_deleted = 0;
    size_t max_level = 0;
    size_t memory_usage_bytes = 0;
    size_t dimension = 0;
    StorageType storage_type = StorageType::Float32;
    DistanceMetric metric = DistanceMetric::L2;

    size_t active_vectors() const { return num_vectors - num_deleted; }
};

} // namespace vdb

#endif // VDB_TYPES_H
