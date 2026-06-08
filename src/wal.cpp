#include "vdb/wal.h"
#include "vdb/hnsw.h"
#include <cstring>
#include <ctime>
#include <chrono>
#include <vector>

namespace vdb {

WAL::WAL(const char* path)
    : file_(nullptr)
    , path_(path)
    , next_lsn_(0)
    , last_synced_lsn_(0)
{
}

WAL::~WAL() {
    close();
}

Status WAL::open() {
    file_ = fopen(path_.c_str(), "ab+");
    if (!file_) return Status::IOError;

    // Count existing records to determine LSN
    fseek(file_, 0, SEEK_END);
    next_lsn_ = ftell(file_);
    last_synced_lsn_ = next_lsn_;
    return Status::Success;
}

void WAL::close() {
    if (file_) {
        fclose(file_);
        file_ = nullptr;
    }
}

void WAL::append_add(idx_t id, const float* vec, size_t dim) {
    if (!file_) return;
    uint8_t op = static_cast<uint8_t>(WalOp::Add);
    uint64_t ts = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    uint64_t data_len = dim * sizeof(float);

    fwrite(&op, 1, 1, file_);
    fwrite(&ts, sizeof(ts), 1, file_);
    fwrite(&id, sizeof(id), 1, file_);
    fwrite(&data_len, sizeof(data_len), 1, file_);
    fwrite(vec, 1, data_len, file_);

    next_lsn_ = ftell(file_);
}

void WAL::append_remove(idx_t id) {
    if (!file_) return;
    uint8_t op = static_cast<uint8_t>(WalOp::Remove);
    uint64_t ts = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    uint64_t data_len = 0;

    fwrite(&op, 1, 1, file_);
    fwrite(&ts, sizeof(ts), 1, file_);
    fwrite(&id, sizeof(id), 1, file_);
    fwrite(&data_len, sizeof(data_len), 1, file_);

    next_lsn_ = ftell(file_);
}

void WAL::sync() {
    if (file_ && next_lsn_ > last_synced_lsn_) {
        fflush(file_);
#ifdef _POSIX_SYNCHRONIZED_IO
        fdatasync(fileno(file_));
#endif
        last_synced_lsn_ = next_lsn_;
    }
}

Status WAL::replay(HNSWIndex* index) {
    if (!file_) return Status::Success;

    fseek(file_, 0, SEEK_SET);

    while (true) {
        uint8_t op;
        if (fread(&op, 1, 1, file_) != 1) break;

        uint64_t ts, data_len;
        idx_t id;

        if (fread(&ts, sizeof(ts), 1, file_) != 1) break;
        if (fread(&id, sizeof(id), 1, file_) != 1) break;
        if (fread(&data_len, sizeof(data_len), 1, file_) != 1) break;

        WalOp wal_op = static_cast<WalOp>(op);

        if (wal_op == WalOp::Add && data_len > 0) {
            std::vector<float> vec(data_len / sizeof(float));
            if (fread(vec.data(), 1, data_len, file_) != data_len) break;
            index->add(id, vec.data(), vec.size());
        } else if (wal_op == WalOp::Remove) {
            index->remove(id);
        } else if (wal_op == WalOp::Clear) {
            break;
        }

        (void)ts;
    }

    return Status::Success;
}

void WAL::truncate() {
    close();
    file_ = fopen(path_.c_str(), "wb");
    if (file_) {
        next_lsn_ = 0;
        last_synced_lsn_ = 0;
    }
}

size_t WAL::get_applied_lsn() const {
    return last_synced_lsn_;
}

} // namespace vdb
