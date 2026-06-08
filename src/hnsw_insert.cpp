#include "vdb/hnsw.h"
#include "vdb/simd.h"
#include <cmath>
#include <algorithm>
#include <cstring>

namespace vdb {

// ============================================================
// Constructor
// ============================================================
HNSWIndex::HNSWIndex(const IndexConfig& config)
    : config_(config)
    , M_(config.M)
    , ef_construction_(config.ef_construction)
    , ef_search_(config.ef_search)
    , dim_(config.dimension)
    , level_mult_(1.0 / std::log(static_cast<double>(M_)))
    , storage_(config.storage_type, config.dimension, config.max_elements)
    , graph_(config.M, config.max_elements)
    , rng_(std::random_device{}())
{
    // Detect SIMD level (informational)
    SimdLevel simd = detect_simd_level();
    (void)simd;  // unused for now, SIMD dispatch is in distance functions

    // Create distance computer based on metric
    distance_ = create_distance(config.metric);

    // Pre-allocate flat vector storage
    vectors_.reserve(config.max_elements * dim_);
    node_to_user_.reserve(config.max_elements);
}

// ============================================================
// compute_distance
// ============================================================
float HNSWIndex::compute_distance(idx_t node_id, const float* query) const {
    const float* vec = &vectors_[node_id * dim_];
    return distance_->compute(vec, query, dim_);
}

// ============================================================
// search_layer  (Malkov & Yashunin Alg. 2)
// ============================================================
std::vector<std::pair<idx_t, float>> HNSWIndex::search_layer(
    const float* query,
    idx_t entry_point,
    size_t ef,
    int level) const
{
    // Min-heap for candidates (closest first)
    using Candidate = std::pair<float, idx_t>;
    auto cmp = [](const Candidate& a, const Candidate& b) { return a.first > b.first; };
    std::priority_queue<Candidate, std::vector<Candidate>, decltype(cmp)> candidates(cmp);

    // Max-heap for results (farthest first — default priority_queue)
    std::priority_queue<Candidate> results;

    // Visited set — indexed by graph node ID (sequential IDs)
    // Use vector<bool> for compact visited tracking
    std::vector<char> visited(graph_.size(), 0);

    float d0 = compute_distance(entry_point, query);
    candidates.emplace(d0, entry_point);
    results.emplace(d0, entry_point);
    visited[entry_point] = 1;

    while (!candidates.empty()) {
        auto [d_c, c] = candidates.top();
        candidates.pop();

        float d_f = results.top().first;
        if (d_c > d_f) break;  // all remaining candidates are farther

        for (idx_t neighbor : graph_.get_neighbors(c, level)) {
            if (visited[neighbor]) continue;
            visited[neighbor] = 1;

            float d_n = compute_distance(neighbor, query);
            d_f = results.top().first;

            if (results.size() < ef || d_n < d_f) {
                candidates.emplace(d_n, neighbor);
                results.emplace(d_n, neighbor);
                if (results.size() > ef) {
                    results.pop();
                }
            }
        }
    }

    // Convert results heap to vector {node_id, distance} sorted ascending
    std::vector<std::pair<idx_t, float>> out;
    out.reserve(results.size());
    while (!results.empty()) {
        out.emplace_back(results.top().second, results.top().first);
        results.pop();
    }
    std::sort(out.begin(), out.end(),
        [](const auto& a, const auto& b) { return a.second < b.second; });

    return out;
}

// ============================================================
// select_neighbors_simple  — return M closest candidates
// ============================================================
std::vector<idx_t> HNSWIndex::select_neighbors_simple(
    const std::vector<std::pair<idx_t, float>>& candidates,
    size_t M) const
{
    // candidates are already sorted by distance ascending from search_layer
    // but we sort again to be safe (in case of different callers)
    std::vector<std::pair<idx_t, float>> sorted = candidates;
    std::sort(sorted.begin(), sorted.end(),
        [](const auto& a, const auto& b) { return a.second < b.second; });

    std::vector<idx_t> result;
    result.reserve(M);
    size_t limit = std::min(M, sorted.size());
    for (size_t i = 0; i < limit; ++i) {
        result.push_back(sorted[i].first);
    }
    return result;
}

// ============================================================
// add  —  HNSW insert (Malkov & Yashunin Alg. 3)
// ============================================================
Status HNSWIndex::add(idx_t id, const float* vector, size_t dim) {
    // Parameter validation
    if (dim != dim_) return Status::DimensionMismatch;
    if (id < 0) return Status::InvalidArgument;
    if (element_count_.load(std::memory_order_relaxed) >= config_.max_elements) {
        return Status::Full;
    }

    WriteLock lock(rwlock_);

    // Duplicate check
    if (user_to_node_.count(id)) return Status::AlreadyExists;

    // Store vector in VectorStorage (persistence layer)
    Status s = storage_.add_vector(id, vector, dim);
    if (s != Status::Success) return s;

    // Generate random level for new node
    int level = HNSWGraph::random_level(level_mult_, rng_);

    // Add node to the graph structure
    idx_t node_id = graph_.add_node(level);
    if (node_id == static_cast<idx_t>(-1)) return Status::Full;

    // Update ID mappings
    user_to_node_[id] = node_id;
    node_to_user_.push_back(id);

    // Store vector in flat array for fast distance computation
    size_t needed = (node_id + 1) * dim_;
    if (vectors_.size() < needed) {
        vectors_.resize(needed);
    }
    std::memcpy(&vectors_[node_id * dim_], vector, dim_ * sizeof(float));

    idx_t entry_point = graph_.get_entry_point();

    // Case: first node in the graph
    if (entry_point == static_cast<idx_t>(-1)) {
        graph_.set_entry_point(node_id);
        graph_.set_max_level(level);
        element_count_.fetch_add(1, std::memory_order_relaxed);
        return Status::Success;
    }

    // --- Greedy traversal from top level down to (level + 1) ---
    // Find the best entry point at each level (Alg. 3, lines 23-27)
    idx_t curr_entry = entry_point;
    int max_level = graph_.get_max_level();

    for (int lvl = max_level; lvl > level; --lvl) {
        auto result = search_layer(vector, curr_entry, 1, lvl);
        if (!result.empty()) {
            curr_entry = result[0].first;  // nearest element at this level
        }
    }

    // --- Connect at levels min(level, max_level) down to 0 ---
    // (Alg. 3, lines 28-40)
    for (int lvl = std::min(level, max_level); lvl >= 0; --lvl) {
        // Search with ef_construction to find candidate neighbors
        auto candidates = search_layer(vector, curr_entry, ef_construction_, lvl);

        // Select M nearest neighbors
        size_t M_l = (lvl == 0) ? graph_.M_max0() : graph_.M_max();
        auto neighbors = select_neighbors_simple(candidates, M_l);

        // Establish bidirectional connections
        for (auto neighbor : neighbors) {
            graph_.add_link(node_id, neighbor, lvl);
        }

        // Update current entry for next level down
        if (!candidates.empty()) {
            curr_entry = candidates[0].first;
        }
    }

    // Update global entry point if this node is at a higher level
    if (level > max_level) {
        graph_.set_entry_point(node_id);
        graph_.set_max_level(level);
    }

    element_count_.fetch_add(1, std::memory_order_relaxed);
    return Status::Success;
}



} // namespace vdb
