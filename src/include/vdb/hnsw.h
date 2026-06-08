#ifndef VDB_HNSW_H
#define VDB_HNSW_H

#include "vdb/types.h"
#include "vdb/hnsw_graph.h"
#include "vdb/storage.h"
#include "vdb/distance.h"
#include "vdb/concurrent.h"
#include <memory>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <random>
#include <queue>
#include <atomic>
#include <cstring>

namespace vdb {

class HNSWIndex {
public:
    explicit HNSWIndex(const IndexConfig& config);
    ~HNSWIndex() = default;

    // Core operations
    Status add(idx_t id, const float* vector, size_t dim);
    Status remove(idx_t id);
    std::vector<std::pair<idx_t, float>> search(const float* query, size_t k, size_t ef);

    // Configuration
    void set_ef_search(size_t ef) { ef_search_ = ef; }
    void set_ef_construction(size_t ef) { ef_construction_ = ef; }
    size_t ef_search() const { return ef_search_; }
    size_t ef_construction() const { return ef_construction_; }

    // Status
    size_t size() const { return element_count_.load(); }
    bool empty() const { return size() == 0; }
    const IndexConfig& config() const { return config_; }

    // Persistence
    Status save(const char* path);
    Status load(const char* path);
    Status recover(const char* path);

    IndexConfig config_;

private:
    // Compute distance from a graph node to a query vector
    float compute_distance(idx_t node_id, const float* query) const;

    // HNSW search layer — used by both insert and search
    std::vector<std::pair<idx_t, float>> search_layer(
        const float* query,
        idx_t entry_point,
        size_t ef,
        int level) const;

    // Select M nearest neighbors (simple heuristic - keep closest)
    std::vector<idx_t> select_neighbors_simple(
        const std::vector<std::pair<idx_t, float>>& candidates,
        size_t M) const;

    size_t M_;
    size_t ef_construction_;
    size_t ef_search_;
    size_t dim_;
    double level_mult_;  // 1/ln(M) for level distribution

    // Core components
    VectorStorage storage_;
    HNSWGraph graph_;
    std::unique_ptr<DistanceComputer> distance_;
    mutable RWLock rwlock_;

    // Flat vector storage by graph node ID (for fast distance computation)
    std::vector<float> vectors_;

    // ID mapping: graph node ID ↔ user-provided ID
    std::vector<idx_t> node_to_user_;
    std::unordered_map<idx_t, idx_t> user_to_node_;

    // RNG for level generation
    std::mt19937 rng_;

    // Active element count
    std::atomic<size_t> element_count_{0};
};

} // namespace vdb

#endif // VDB_HNSW_H
