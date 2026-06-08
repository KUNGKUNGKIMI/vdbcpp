#include "vdb/serialize.h"
#include "vdb/hnsw.h"
#include <cstring>
#include <algorithm>

namespace vdb {

void config_to_header(const IndexConfig& config, size_t wal_lsn, FileHeader& header) {
    std::memcpy(header.magic, kMagic, 8);
    header.version = kVersion;
    header.storage_type = static_cast<uint8_t>(config.storage_type);
    header.metric = static_cast<uint8_t>(config.metric);
    header.dimension = static_cast<uint64_t>(config.dimension);
    header.M = static_cast<uint64_t>(config.M);
    header.ef_construction = static_cast<uint64_t>(config.ef_construction);
    header.ef_search = static_cast<uint64_t>(config.ef_search);
    header.max_elements = static_cast<uint64_t>(config.max_elements);
    header.wal_lsn = static_cast<uint64_t>(wal_lsn);
    header.checksum = 0;
}

void header_to_config(const FileHeader& header, IndexConfig& config, size_t& wal_lsn) {
    config.storage_type = static_cast<StorageType>(header.storage_type);
    config.metric = static_cast<DistanceMetric>(header.metric);
    config.dimension = static_cast<size_t>(header.dimension);
    config.M = static_cast<size_t>(header.M);
    config.ef_construction = static_cast<size_t>(header.ef_construction);
    config.ef_search = static_cast<size_t>(header.ef_search);
    config.max_elements = static_cast<size_t>(header.max_elements);
    wal_lsn = static_cast<size_t>(header.wal_lsn);
}

uint32_t compute_checksum(FileHeader& header) {
    uint32_t saved = header.checksum;
    header.checksum = 0;
    uint32_t cs = 0;
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&header);
    for (size_t i = 0; i < sizeof(FileHeader); ++i) {
        cs ^= bytes[i];
    }
    header.checksum = saved;
    return cs;
}

Status write_header(FILE* f, const IndexConfig& config, size_t wal_lsn) {
    FileHeader header;
    config_to_header(config, wal_lsn, header);
    header.checksum = compute_checksum(header);

    if (fwrite(&header, sizeof(FileHeader), 1, f) != 1) {
        return Status::IOError;
    }
    return Status::Success;
}

Status read_header(FILE* f, IndexConfig& config, size_t& wal_lsn) {
    FileHeader header;
    if (fread(&header, sizeof(FileHeader), 1, f) != 1) {
        return Status::IOError;
    }

    if (std::memcmp(header.magic, kMagic, 8) != 0) {
        return Status::Corrupted;
    }

    uint32_t stored_cs = header.checksum;
    uint32_t expected_cs = compute_checksum(header);
    if (stored_cs != expected_cs) {
        return Status::Corrupted;
    }

    if (header.version != kVersion) {
        return Status::NotSupported;
    }

    header_to_config(header, config, wal_lsn);
    return Status::Success;
}

// ============================================================
// HNSWIndex save / load / recover
// ============================================================

Status HNSWIndex::save(const char* path) {
    ReadLock lock(rwlock_);

    FILE* f = fopen(path, "wb");
    if (!f) return Status::IOError;

    // Write header
    auto status = write_header(f, config_, 0);
    if (status != Status::Success) { fclose(f); return status; }

    // Write vector section
    size_t num_nodes = graph_.size();
    if (fwrite(&num_nodes, sizeof(size_t), 1, f) != 1) {
        fclose(f); return Status::IOError;
    }

    for (size_t i = 0; i < num_nodes; ++i) {
        idx_t user_id = node_to_user_[i];
        if (fwrite(&user_id, sizeof(idx_t), 1, f) != 1) {
            fclose(f); return Status::IOError;
        }
        if (fwrite(&vectors_[i * dim_], sizeof(float), dim_, f) != dim_) {
            fclose(f); return Status::IOError;
        }
    }

    // Write graph section
    idx_t entry_point = graph_.get_entry_point();
    int max_level = graph_.get_max_level();
    if (fwrite(&entry_point, sizeof(idx_t), 1, f) != 1) { fclose(f); return Status::IOError; }
    if (fwrite(&max_level, sizeof(int), 1, f) != 1) { fclose(f); return Status::IOError; }
    if (fwrite(&num_nodes, sizeof(size_t), 1, f) != 1) { fclose(f); return Status::IOError; }

    for (size_t i = 0; i < num_nodes; ++i) {
        int level = graph_.get_level(static_cast<idx_t>(i));
        if (fwrite(&level, sizeof(int), 1, f) != 1) { fclose(f); return Status::IOError; }

        for (int lvl = 0; lvl <= level; ++lvl) {
            const auto& nbrs = graph_.get_neighbors(static_cast<idx_t>(i), lvl);
            size_t nbr_count = nbrs.size();
            if (fwrite(&nbr_count, sizeof(size_t), 1, f) != 1) { fclose(f); return Status::IOError; }
            if (nbr_count > 0) {
                if (fwrite(nbrs.data(), sizeof(idx_t), nbr_count, f) != nbr_count) {
                    fclose(f); return Status::IOError;
                }
            }
        }
    }

    fclose(f);
    return Status::Success;
}

Status HNSWIndex::load(const char* path) {
    WriteLock lock(rwlock_);

    FILE* f = fopen(path, "rb");
    if (!f) return Status::IOError;

    // Read and validate header
    IndexConfig file_config;
    size_t wal_lsn;
    auto status = read_header(f, file_config, wal_lsn);
    if (status != Status::Success) { fclose(f); return status; }

    // Clear all existing state
    storage_.clear();
    vectors_.clear();
    node_to_user_.clear();
    user_to_node_.clear();
    element_count_.store(0, std::memory_order_relaxed);

    // Read vector section
    size_t num_nodes;
    if (fread(&num_nodes, sizeof(size_t), 1, f) != 1) { fclose(f); return Status::IOError; }

    dim_ = file_config.dimension;
    vectors_.resize(num_nodes * dim_);

    std::vector<float> buf(dim_);
    for (size_t i = 0; i < num_nodes; ++i) {
        idx_t user_id;
        if (fread(&user_id, sizeof(idx_t), 1, f) != 1) { fclose(f); return Status::IOError; }
        if (fread(buf.data(), sizeof(float), dim_, f) != dim_) { fclose(f); return Status::IOError; }

        std::memcpy(&vectors_[i * dim_], buf.data(), dim_ * sizeof(float));
        storage_.add_vector(user_id, buf.data(), dim_);
        node_to_user_.push_back(user_id);
        user_to_node_[user_id] = static_cast<idx_t>(i);
    }

    // Read graph section
    idx_t entry_point;
    int max_level;
    size_t graph_num_nodes;
    if (fread(&entry_point, sizeof(idx_t), 1, f) != 1) { fclose(f); return Status::IOError; }
    if (fread(&max_level, sizeof(int), 1, f) != 1) { fclose(f); return Status::IOError; }
    if (fread(&graph_num_nodes, sizeof(size_t), 1, f) != 1) { fclose(f); return Status::IOError; }

    if (graph_num_nodes != num_nodes) { fclose(f); return Status::Corrupted; }

    // Read all node data into memory first
    struct NodeData {
        int level;
        std::vector<std::vector<idx_t>> neighbors;
    };
    std::vector<NodeData> node_data(graph_num_nodes);

    for (size_t i = 0; i < graph_num_nodes; ++i) {
        if (fread(&node_data[i].level, sizeof(int), 1, f) != 1) { fclose(f); return Status::IOError; }
        node_data[i].neighbors.resize(static_cast<size_t>(node_data[i].level) + 1);

        for (int lvl = 0; lvl <= node_data[i].level; ++lvl) {
            size_t nbr_count;
            if (fread(&nbr_count, sizeof(size_t), 1, f) != 1) { fclose(f); return Status::IOError; }
            node_data[i].neighbors[static_cast<size_t>(lvl)].resize(nbr_count);
            if (nbr_count > 0) {
                if (fread(node_data[i].neighbors[static_cast<size_t>(lvl)].data(),
                           sizeof(idx_t), nbr_count, f) != nbr_count) {
                    fclose(f); return Status::IOError;
                }
            }
        }
    }

    fclose(f);

    // Reconstruct graph: replace existing graph_ with a fresh one
    graph_ = HNSWGraph(file_config.M, file_config.max_elements);

    // Add all nodes with their levels
    for (size_t i = 0; i < graph_num_nodes; ++i) {
        idx_t node_id = graph_.add_node(node_data[i].level);
        if (node_id != static_cast<idx_t>(i)) { return Status::Corrupted; }
    }

    // Add all neighbor links (bidirectional add_link handles reverse links)
    for (size_t i = 0; i < graph_num_nodes; ++i) {
        for (int lvl = 0; lvl <= node_data[i].level; ++lvl) {
            for (idx_t nbr : node_data[i].neighbors[static_cast<size_t>(lvl)]) {
                graph_.add_link(static_cast<idx_t>(i), nbr, lvl);
            }
        }
    }

    graph_.set_entry_point(entry_point);
    graph_.set_max_level(max_level);
    element_count_.store(num_nodes, std::memory_order_relaxed);

    return Status::Success;
}

} // namespace vdb

