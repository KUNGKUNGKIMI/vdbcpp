#include "vdb/vdb.h"
#include "vdb/hnsw.h"
#include <cstring>

extern "C" {

vdb_index_t* vdb_create(const vdb_config_t* config) {
    if (!config) return nullptr;
    vdb::IndexConfig cfg;
    cfg.storage_type = static_cast<vdb::StorageType>(config->storage_type);
    cfg.metric = static_cast<vdb::DistanceMetric>(config->metric);
    cfg.dimension = config->dimension;
    cfg.M = config->M;
    cfg.ef_construction = config->ef_construction;
    cfg.ef_search = config->ef_search;
    cfg.max_elements = config->max_elements;
    cfg.enable_wal = config->enable_wal != 0;

    if (cfg.validate() != vdb::Status::Success) return nullptr;

    auto* idx = new vdb::HNSWIndex(cfg);
    return reinterpret_cast<vdb_index_t*>(idx);
}

void vdb_destroy(vdb_index_t* idx) {
    delete reinterpret_cast<vdb::HNSWIndex*>(idx);
}

int vdb_add(vdb_index_t* idx, int64_t id, const float* vec, size_t dim) {
    auto* index = reinterpret_cast<vdb::HNSWIndex*>(idx);
    return static_cast<int>(index->add(id, vec, dim));
}

int vdb_add_int8(vdb_index_t* idx, int64_t id, const int8_t* vec, size_t dim) {
    (void)idx; (void)id; (void)vec; (void)dim;
    return VDB_NOT_SUPPORTED;
}

int vdb_add_binary(vdb_index_t* idx, int64_t id, const uint8_t* vec, size_t bytes) {
    (void)idx; (void)id; (void)vec; (void)bytes;
    return VDB_NOT_SUPPORTED;
}

int vdb_search(vdb_index_t* idx, const float* query, size_t k,
               int64_t* ids, float* distances)
{
    if (!idx || !query || !ids || k == 0) return VDB_INVALID_ARG;
    auto* index = reinterpret_cast<vdb::HNSWIndex*>(idx);
    auto results = index->search(query, k, index->config_.ef_search);

    size_t count = results.size();
    for (size_t i = 0; i < count && i < k; ++i) {
        ids[i] = results[i].first;
        if (distances) distances[i] = results[i].second;
    }
    return static_cast<int>(count);
}

int vdb_remove(vdb_index_t* idx, int64_t id) {
    auto* index = reinterpret_cast<vdb::HNSWIndex*>(idx);
    return static_cast<int>(index->remove(id));
}

int vdb_save(vdb_index_t* idx, const char* path) {
    auto* index = reinterpret_cast<vdb::HNSWIndex*>(idx);
    return static_cast<int>(index->save(path));
}

vdb_index_t* vdb_load(const char* path) {
    auto* index = new vdb::HNSWIndex(vdb::IndexConfig{});
    if (index->load(path) != vdb::Status::Success) {
        delete index;
        return nullptr;
    }
    return reinterpret_cast<vdb_index_t*>(index);
}

vdb_index_t* vdb_open(const char* path, int recover) {
    auto* index = new vdb::HNSWIndex(vdb::IndexConfig{});
    vdb::Status s;
    if (recover) {
        s = index->recover(path);
    } else {
        s = index->load(path);
    }
    if (s != vdb::Status::Success) {
        delete index;
        return nullptr;
    }
    return reinterpret_cast<vdb_index_t*>(index);
}

size_t vdb_size(vdb_index_t* idx) {
    auto* index = reinterpret_cast<vdb::HNSWIndex*>(idx);
    return index->size();
}

void vdb_set_ef_search(vdb_index_t* idx, size_t ef) {
    auto* index = reinterpret_cast<vdb::HNSWIndex*>(idx);
    index->set_ef_search(ef);
}

void vdb_set_ef_construction(vdb_index_t* idx, size_t ef) {
    auto* index = reinterpret_cast<vdb::HNSWIndex*>(idx);
    index->set_ef_construction(ef);
}

int vdb_clear(vdb_index_t* idx) {
    auto* index = reinterpret_cast<vdb::HNSWIndex*>(idx);
    (void)index;
    return VDB_NOT_SUPPORTED;
}

}  // extern "C"
