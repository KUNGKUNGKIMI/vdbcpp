#ifndef VDB_WAL_H
#define VDB_WAL_H

#include "vdb/types.h"
#include <cstdio>
#include <string>

namespace vdb {

class HNSWIndex;

enum class WalOp : uint8_t {
    Add = 1,
    Remove = 2,
    Clear = 3,
};

class WAL {
public:
    explicit WAL(const char* path);
    ~WAL();

    Status open();
    void close();

    void append_add(idx_t id, const float* vec, size_t dim);
    void append_remove(idx_t id);

    void sync();
    Status replay(HNSWIndex* index);
    void truncate();
    size_t get_applied_lsn() const;

private:
    FILE* file_ = nullptr;
    std::string path_;
    size_t next_lsn_ = 0;
    size_t last_synced_lsn_ = 0;
};

} // namespace vdb

#endif
