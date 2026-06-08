#ifndef VDB_SERIALIZE_H
#define VDB_SERIALIZE_H

#include "vdb/types.h"
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

namespace vdb {

// ============================================================
// File format:
// [FileHeader: ~40 bytes] - magic, version, config, checksum
// [Vector Section]
//   num_nodes (size_t)
//   for each node: user_id (idx_t) + vector (dim * sizeof(float))
// [Graph Section]
//   entry_point (idx_t)
//   max_level (int)
//   num_nodes (size_t)
//   for each node:
//     level (int)
//     for each lvl in 0..level:
//       num_neighbors (size_t)
//       neighbor_ids (idx_t[num_neighbors])
// ============================================================

constexpr const char kMagic[8] = {'V', 'D', 'B', 'I', 'D', 'X', '0', '1'};
constexpr uint32_t kVersion = 1;

#pragma pack(push, 1)
struct FileHeader {
    char magic[8] = {'V', 'D', 'B', 'I', 'D', 'X', '0', '1'};  // "VDBIDX01"
    uint32_t version = 1;
    uint8_t storage_type;
    uint8_t metric;
    uint32_t checksum;    // XOR checksum of all other fields
    uint64_t dimension;
    uint64_t M;
    uint64_t ef_construction;
    uint64_t ef_search;
    uint64_t max_elements;
    uint64_t wal_lsn;     // last applied WAL position (0 if WAL disabled)
};
#pragma pack(pop)

// Store IndexConfig into a FileHeader (no I/O, just field mapping)
void config_to_header(const IndexConfig& config, size_t wal_lsn, FileHeader& header);

// Restore IndexConfig from a FileHeader (no I/O)
void header_to_config(const FileHeader& header, IndexConfig& config, size_t& wal_lsn);

// Compute and set the checksum field
uint32_t compute_checksum(FileHeader& header);

// Write header to file
Status write_header(FILE* f, const IndexConfig& config, size_t wal_lsn);

// Read header from file and validate magic/version/checksum
Status read_header(FILE* f, IndexConfig& config, size_t& wal_lsn);

} // namespace vdb

#endif // VDB_SERIALIZE_H
