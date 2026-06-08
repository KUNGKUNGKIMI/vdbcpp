#include "vdb/hnsw.h"
#include <algorithm>

namespace vdb {

Status HNSWIndex::remove(idx_t id) {
    WriteLock lock(rwlock_);

    if (!storage_.contains(id)) {
        return Status::NotFound;
    }

    Status status = storage_.remove_vector(id);
    if (status != Status::Success) return status;

    auto it = user_to_node_.find(id);
    if (it == user_to_node_.end()) {
        element_count_.fetch_sub(1, std::memory_order_relaxed);
        return Status::Error;
    }
    idx_t node_id = it->second;

    if (graph_.has_node(node_id)) {
        int level = graph_.get_level(node_id);

        for (int l = 0; l <= level; ++l) {
            auto neighbors_copy = graph_.get_neighbors(node_id, l);

            for (idx_t nbr : neighbors_copy) {
                if (!graph_.has_node(nbr)) continue;
                if (l > graph_.get_level(nbr)) continue;

                auto& rev_nbrs = graph_.get_neighbors_mut(nbr, l);
                auto rv = std::find(rev_nbrs.begin(), rev_nbrs.end(), node_id);
                if (rv != rev_nbrs.end()) {
                    rev_nbrs.erase(rv);
                }
            }
        }

        for (int l = 0; l <= level; ++l) {
            graph_.get_neighbors_mut(node_id, l).clear();
        }

        if (graph_.get_entry_point() == node_id) {
            bool found = false;
            for (idx_t i = 0; i < static_cast<idx_t>(graph_.size()); ++i) {
                if (i == node_id) continue;
                if (i < static_cast<idx_t>(node_to_user_.size()) &&
                    storage_.contains(node_to_user_[i])) {
                    graph_.set_entry_point(i);
                    found = true;
                    break;
                }
            }
            if (!found) {
                graph_.set_entry_point(-1);
                graph_.set_max_level(-1);
            }
        }
    }

    element_count_.fetch_sub(1, std::memory_order_relaxed);
    return Status::Success;
}

} // namespace vdb
