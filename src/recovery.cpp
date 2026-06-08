#include "vdb/hnsw.h"
#include "vdb/wal.h"
#include <cstdio>
#include <string>

namespace vdb {

Status HNSWIndex::recover(const char* path) {
    Status s = load(path);

    if (s == Status::Success) {
        std::string wal_path = std::string(path) + ".wal";
        WAL wal(wal_path.c_str());

        if (wal.open() == Status::Success) {
            wal.replay(this);
            wal.truncate();
        }
    }

    return s;
}

} // namespace vdb
