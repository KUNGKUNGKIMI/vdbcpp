#include "vdb/hnsw.h"
#include <algorithm>

namespace vdb {

std::vector<std::pair<idx_t, float>> HNSWIndex::search(
    const float* query, size_t k, size_t ef)
{
    ReadLock lock(rwlock_);

    if (element_count_.load(std::memory_order_relaxed) == 0) {
        return {};
    }

    idx_t entry_point = graph_.get_entry_point();
    if (entry_point < 0) {
        return {};
    }

    int max_level = graph_.get_max_level();

    idx_t curr_entry = entry_point;
    for (int lvl = max_level; lvl > 0; --lvl) {
        auto layer_result = search_layer(query, curr_entry, 1, lvl);
        if (!layer_result.empty()) {
            curr_entry = layer_result[0].first;
        }
    }

    auto result = search_layer(query, curr_entry, ef, 0);

    std::vector<std::pair<idx_t, float>> output;
    size_t count = std::min(k, result.size());
    output.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        idx_t node_id = result[i].first;
        idx_t user_id = (node_id < static_cast<idx_t>(node_to_user_.size()))
                        ? node_to_user_[node_id] : static_cast<idx_t>(-1);
        output.emplace_back(user_id, result[i].second);
    }
    return output;
}

} // namespace vdb
