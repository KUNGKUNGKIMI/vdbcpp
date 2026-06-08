#include "vdb/storage.h"
#include <algorithm>
#include <cstring>

namespace vdb {

VectorStorage::VectorStorage(StorageType type, size_t dimension, size_t max_elements)
    : storage_type_(type)
    , dimension_(dimension)
    , max_elements_(max_elements)
{
    float_data_.reserve(max_elements * dimension);
    int8_data_.reserve(max_elements * dimension);
    binary_data_.reserve(max_elements * dimension);
    idx_to_id_.reserve(max_elements);
    deleted_.reserve(max_elements);
}

Status VectorStorage::add_vector(idx_t id, const float* vector, size_t dim) {
    if (storage_type_ != StorageType::Float32) return Status::InvalidArgument;
    if (dim != dimension_) return Status::DimensionMismatch;
    if (id_to_idx_.count(id)) return Status::AlreadyExists;
    if (id < 0) return Status::InvalidArgument;

    size_t idx;
    if (!free_indices_.empty()) {
        idx = free_indices_.back();
        free_indices_.pop_back();
        // Overwrite existing data at this index
        std::memcpy(&float_data_[idx * dimension_], vector, dim * sizeof(float));
        id_to_idx_[id] = idx;
        idx_to_id_[idx] = id;
        deleted_[idx] = false;
    } else {
        if (next_idx_ >= max_elements_) return Status::Full;
        idx = next_idx_++;
        float_data_.resize(idx * dimension_ + dim);
        std::memcpy(&float_data_[idx * dimension_], vector, dim * sizeof(float));
        id_to_idx_[id] = idx;
        idx_to_id_.push_back(id);
        id_to_idx_reverse_.push_back(id);
        deleted_.push_back(false);
    }
    return Status::Success;
}

Status VectorStorage::add_vector_int8(idx_t id, const int8_t* vector, size_t dim) {
    if (storage_type_ != StorageType::Int8) return Status::InvalidArgument;
    if (dim != dimension_) return Status::DimensionMismatch;
    if (id_to_idx_.count(id)) return Status::AlreadyExists;
    if (id < 0) return Status::InvalidArgument;

    size_t idx;
    if (!free_indices_.empty()) {
        idx = free_indices_.back();
        free_indices_.pop_back();
        std::memcpy(&int8_data_[idx * dimension_], vector, dim);
        id_to_idx_[id] = idx;
        idx_to_id_[idx] = id;
        deleted_[idx] = false;
    } else {
        if (next_idx_ >= max_elements_) return Status::Full;
        idx = next_idx_++;
        int8_data_.resize(idx * dimension_ + dim);
        std::memcpy(&int8_data_[idx * dimension_], vector, dim);
        id_to_idx_[id] = idx;
        idx_to_id_.push_back(id);
        id_to_idx_reverse_.push_back(id);
        deleted_.push_back(false);
    }
    return Status::Success;
}

Status VectorStorage::add_vector_binary(idx_t id, const uint8_t* vector, size_t bytes) {
    if (storage_type_ != StorageType::Binary) return Status::InvalidArgument;
    size_t expected_bytes = (dimension_ + 7) / 8;
    if (bytes != expected_bytes) return Status::DimensionMismatch;
    if (id_to_idx_.count(id)) return Status::AlreadyExists;

    size_t idx;
    if (!free_indices_.empty()) {
        idx = free_indices_.back();
        free_indices_.pop_back();
        std::memcpy(&binary_data_[idx * expected_bytes], vector, bytes);
        id_to_idx_[id] = idx;
        idx_to_id_[idx] = id;
        deleted_[idx] = false;
    } else {
        if (next_idx_ >= max_elements_) return Status::Full;
        idx = next_idx_++;
        binary_data_.resize(idx * expected_bytes + bytes);
        std::memcpy(&binary_data_[idx * expected_bytes], vector, bytes);
        id_to_idx_[id] = idx;
        idx_to_id_.push_back(id);
        id_to_idx_reverse_.push_back(id);
        deleted_.push_back(false);
    }
    return Status::Success;
}

const float* VectorStorage::get_vector(idx_t id) const {
    auto it = id_to_idx_.find(id);
    if (it == id_to_idx_.end()) return nullptr;
    size_t idx = it->second;
    if (deleted_[idx]) return nullptr;
    if (storage_type_ != StorageType::Float32) return nullptr;
    if (idx >= float_data_.size() / dimension_) return nullptr;
    return &float_data_[idx * dimension_];
}

const int8_t* VectorStorage::get_vector_int8(idx_t id) const {
    auto it = id_to_idx_.find(id);
    if (it == id_to_idx_.end()) return nullptr;
    size_t idx = it->second;
    if (deleted_[idx]) return nullptr;
    if (storage_type_ != StorageType::Int8) return nullptr;
    return &int8_data_[idx * dimension_];
}

const uint8_t* VectorStorage::get_vector_binary(idx_t id) const {
    auto it = id_to_idx_.find(id);
    if (it == id_to_idx_.end()) return nullptr;
    size_t idx = it->second;
    if (deleted_[idx]) return nullptr;
    if (storage_type_ != StorageType::Binary) return nullptr;
    return &binary_data_[idx * ((dimension_ + 7) / 8)];
}

Status VectorStorage::remove_vector(idx_t id) {
    auto it = id_to_idx_.find(id);
    if (it == id_to_idx_.end()) return Status::NotFound;
    size_t idx = it->second;
    if (deleted_[idx]) return Status::NotFound;
    deleted_[idx] = true;
    id_to_idx_.erase(it);
    free_indices_.push_back(idx);
    return Status::Success;
}

bool VectorStorage::contains(idx_t id) const {
    auto it = id_to_idx_.find(id);
    if (it == id_to_idx_.end()) return false;
    return !deleted_[it->second];
}

size_t VectorStorage::size() const {
    return id_to_idx_.size();
}

size_t VectorStorage::active_size() const {
    return id_to_idx_.size();
}

void VectorStorage::clear() {
    id_to_idx_.clear();
    idx_to_id_.clear();
    id_to_idx_reverse_.clear();
    deleted_.clear();
    float_data_.clear();
    int8_data_.clear();
    binary_data_.clear();
    free_indices_.clear();
    next_idx_ = 0;
}

} // namespace vdb
