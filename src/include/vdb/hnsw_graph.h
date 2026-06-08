#ifndef VDB_HNSW_GRAPH_H
#define VDB_HNSW_GRAPH_H

#include "vdb/types.h"
#include <vector>
#include <algorithm>
#include <random>

namespace vdb {

class HNSWGraph {
public:
    HNSWGraph(size_t M, size_t max_elements);
    ~HNSWGraph() = default;

    idx_t add_node(int level);
    void add_link(idx_t from, idx_t to, int level);
    const std::vector<idx_t>& get_neighbors(idx_t id, int level) const;
    std::vector<idx_t>& get_neighbors_mut(idx_t id, int level);
    int get_level(idx_t id) const;
    bool has_node(idx_t id) const;

    idx_t get_entry_point() const { return entry_point_; }
    void set_entry_point(idx_t id) { entry_point_ = id; }
    int get_max_level() const { return max_level_; }
    void set_max_level(int level) { max_level_ = level; }
    size_t size() const { return nodes_.size(); }

    // Random level generation (exponential decay)
    static int random_level(double level_mult, std::mt19937& rng);

    size_t M() const { return M_; }
    size_t M_max() const { return M_; }
    size_t M_max0() const { return 2 * M_; }  // level 0 gets 2*M neighbors

private:
    struct Node {
        int level;
        std::vector<std::vector<idx_t>> neighbors;  // per-level neighbor lists
    };

    size_t M_;
    size_t max_elements_;
    idx_t entry_point_ = -1;
    int max_level_ = -1;
    std::vector<Node> nodes_;
    std::mt19937 rng_;
};

} // namespace vdb

#endif // VDB_HNSW_GRAPH_H
