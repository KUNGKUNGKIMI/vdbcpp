#include "vdb/pool.h"
#include <algorithm>

namespace vdb {

GraphNodePool::GraphNodePool(size_t initial_capacity)
    : capacity_(initial_capacity)
    , allocated_count_(0)
{
    free_list_.reserve(initial_capacity);
}

idx_t GraphNodePool::allocate() {
    if (!free_list_.empty()) {
        idx_t id = free_list_.back();
        free_list_.pop_back();
        ++allocated_count_;
        return id;
    }

    if (allocated_count_ >= capacity_) {
        size_t old_cap = capacity_;
        capacity_ = std::max(capacity_ * 2, size_t(1));
        for (size_t i = old_cap; i < capacity_; ++i) {
            free_list_.push_back(static_cast<idx_t>(i));
        }
        idx_t id = free_list_.back();
        free_list_.pop_back();
        ++allocated_count_;
        return id;
    }

    idx_t id = static_cast<idx_t>(allocated_count_);
    ++allocated_count_;
    return id;
}

void GraphNodePool::deallocate(idx_t id) {
    if (id < 0 || static_cast<size_t>(id) >= capacity_) return;
    free_list_.push_back(id);
    --allocated_count_;
}

void GraphNodePool::reserve(size_t n) {
    if (n <= capacity_) return;

    for (size_t i = capacity_; i < n; ++i) {
        free_list_.push_back(static_cast<idx_t>(i));
    }
    capacity_ = n;
}

} // namespace vdb
