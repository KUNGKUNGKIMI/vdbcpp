#ifndef VDB_STORAGE_H
#define VDB_STORAGE_H

#include "vdb/types.h"
#include <vector>
#include <unordered_map>
#include <cstring>

namespace vdb {

class VectorStorage {
public:
    VectorStorage(StorageType type, size_t dimension, size_t max_elements);
    ~VectorStorage() = default;

    Status add_vector(idx_t id, const float* vector, size_t dim);
    Status add_vector_int8(idx_t id, const int8_t* vector, size_t dim);
    Status add_vector_binary(idx_t id, const uint8_t* vector, size_t bytes);

    const float* get_vector(idx_t id) const;
    const int8_t* get_vector_int8(idx_t id) const;
    const uint8_t* get_vector_binary(idx_t id) const;

    Status remove_vector(idx_t id);
    bool contains(idx_t id) const;
    size_t size() const;
    size_t active_size() const;
    StorageType type() const { return storage_type_; }
    size_t dimension() const { return dimension_; }
    void clear();

    // Serialization helpers
    const float* get_all_float32() const { return float_data_.data(); }
    size_t data_size() const { return float_data_.size() / dimension_; }
    const std::vector<idx_t>& id_mapping() const { return id_to_idx_reverse_; }

private:
    StorageType storage_type_;
    size_t dimension_;
    size_t max_elements_;
    size_t element_bytes_;  // bytes per vector element

    // ID management
    std::unordered_map<idx_t, size_t> id_to_idx_;  // ID → internal index
    std::vector<idx_t> idx_to_id_;                  // internal index → ID
    std::vector<idx_t> id_to_idx_reverse_;          // same as idx_to_id_ (alias for serialization)
    std::vector<bool> deleted_;
    size_t next_idx_ = 0;

    // Raw vector storage (contiguous)
    std::vector<float> float_data_;
    std::vector<int8_t> int8_data_;
    std::vector<uint8_t> binary_data_;

    // Freelist for reuse
    std::vector<size_t> free_indices_;
};

} // namespace vdb

#endif // VDB_STORAGE_H
