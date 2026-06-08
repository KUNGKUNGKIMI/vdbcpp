#include "vdb/hnsw_graph.h"
#include <cmath>
#include <stdexcept>

namespace vdb {

HNSWGraph::HNSWGraph(size_t M, size_t max_elements)
    : M_(M)
    , max_elements_(max_elements)
    , rng_(std::random_device{}())
{
    nodes_.reserve(max_elements);
}

idx_t HNSWGraph::add_node(int level) {
    if (nodes_.size() >= max_elements_) return -1;
    Node node;
    node.level = level;
    node.neighbors.resize(level + 1);
    for (int l = 0; l <= level; ++l) {
        size_t max_nbrs = (l == 0) ? M_max0() : M_max();
        node.neighbors[l].reserve(max_nbrs);
    }
    idx_t id = static_cast<idx_t>(nodes_.size());
    nodes_.push_back(std::move(node));
    return id;
}

void HNSWGraph::add_link(idx_t from, idx_t to, int level) {
    if (from >= nodes_.size() || to >= nodes_.size()) return;
    if (level > nodes_[from].level) return;

    auto& nbrs = nodes_[from].neighbors[level];
    // Check if already linked
    if (std::find(nbrs.begin(), nbrs.end(), to) == nbrs.end()) {
        size_t max_nbrs = (level == 0) ? M_max0() : M_max();
        if (nbrs.size() < max_nbrs) {
            nbrs.push_back(to);
        }
    }

    // Bidirectional: add reverse link
    if (to < nodes_.size() && level <= nodes_[to].level) {
        auto& rev_nbrs = nodes_[to].neighbors[level];
        if (std::find(rev_nbrs.begin(), rev_nbrs.end(), from) == rev_nbrs.end()) {
            rev_nbrs.push_back(from);
        }
    }
}

const std::vector<idx_t>& HNSWGraph::get_neighbors(idx_t id, int level) const {
    static const std::vector<idx_t> empty;
    if (id >= nodes_.size() || level > nodes_[id].level) return empty;
    return nodes_[id].neighbors[level];
}

std::vector<idx_t>& HNSWGraph::get_neighbors_mut(idx_t id, int level) {
    if (id >= nodes_.size() || level > nodes_[id].level) {
        throw std::out_of_range("Node or level out of range");
    }
    return nodes_[id].neighbors[level];
}

int HNSWGraph::get_level(idx_t id) const {
    if (id >= nodes_.size()) return -1;
    return nodes_[id].level;
}

bool HNSWGraph::has_node(idx_t id) const {
    return id >= 0 && id < static_cast<idx_t>(nodes_.size());
}

int HNSWGraph::random_level(double level_mult, std::mt19937& rng) {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    double r = dist(rng);
    // level = -ln(r) * level_mult  (exponential distribution)
    int level = static_cast<int>(-std::log(r) * level_mult);
    return level;
}

} // namespace vdb
