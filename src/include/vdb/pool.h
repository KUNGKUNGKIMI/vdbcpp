#ifndef VDB_POOL_H
#define VDB_POOL_H

#include "vdb/types.h"
#include <vector>

namespace vdb {

class GraphNodePool {
public:
    explicit GraphNodePool(size_t initial_capacity = 1024);
    ~GraphNodePool() = default;

    idx_t allocate();
    void deallocate(idx_t id);

    size_t capacity() const { return capacity_; }
    size_t size() const { return allocated_count_; }
    size_t free_count() const { return free_list_.size(); }
    void reserve(size_t n);

private:
    size_t capacity_;
    size_t allocated_count_;
    std::vector<idx_t> free_list_;
};

} // namespace vdb

#endif // VDB_POOL_H
