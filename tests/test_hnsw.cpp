#include <gtest/gtest.h>
#include "vdb/hnsw.h"
#include "vdb/hnsw_graph.h"
#include <random>
#include <algorithm>

using namespace vdb;

// ============================================================
// HNSWGraph unit tests (existing)
// ============================================================

TEST(HNSWGraphTest, AddNode) {
    HNSWGraph graph(16, 1000);
    idx_t id = graph.add_node(3);
    EXPECT_GE(id, 0);
    EXPECT_TRUE(graph.has_node(id));
    EXPECT_EQ(graph.get_level(id), 3);
}

TEST(HNSWGraphTest, AddLinkBidirectional) {
    HNSWGraph graph(16, 1000);
    idx_t a = graph.add_node(1);
    idx_t b = graph.add_node(1);

    graph.add_link(a, b, 0);
    auto& nbrs_a = graph.get_neighbors(a, 0);
    auto& nbrs_b = graph.get_neighbors(b, 0);

    EXPECT_NE(std::find(nbrs_a.begin(), nbrs_a.end(), b), nbrs_a.end());
    EXPECT_NE(std::find(nbrs_b.begin(), nbrs_b.end(), a), nbrs_b.end());
}

TEST(HNSWGraphTest, EntryPoint) {
    HNSWGraph graph(16, 1000);
    idx_t id = graph.add_node(5);
    graph.set_entry_point(id);
    EXPECT_EQ(graph.get_entry_point(), id);
}

TEST(HNSWGraphTest, MaxLevel) {
    HNSWGraph graph(16, 1000);
    graph.add_node(3);
    graph.add_node(5);
    graph.set_max_level(5);
    EXPECT_EQ(graph.get_max_level(), 5);
}

TEST(HNSWGraphTest, LevelDistribution) {
    std::mt19937 rng(42);
    std::vector<int> levels;
    for (int i = 0; i < 10000; ++i) {
        levels.push_back(HNSWGraph::random_level(1.0 / std::log(16), rng));
    }
    // Most nodes should be level 0
    int count_level_0 = std::count(levels.begin(), levels.end(), 0);
    EXPECT_GT(count_level_0, 5000);  // > 50% at level 0
}

TEST(HNSWGraphTest, LinkLimit) {
    HNSWGraph graph(4, 100);  // M=4 -> M_max0=8 for level 0
    idx_t center = graph.add_node(0);

    // Add 20 links, should be capped at M_max0=8
    for (idx_t i = 0; i < 20; ++i) {
        idx_t other = graph.add_node(0);
        graph.add_link(center, other, 0);
    }

    auto& nbrs = graph.get_neighbors(center, 0);
    EXPECT_LE(nbrs.size(), 8);
}

TEST(HNSWGraphTest, LevelAccessBounds) {
    HNSWGraph graph(16, 100);
    idx_t id = graph.add_node(2);
    // Level 0,1,2 should work, level 3 should return empty
    EXPECT_NO_THROW(graph.get_neighbors(id, 0));
    EXPECT_NO_THROW(graph.get_neighbors(id, 2));
    EXPECT_TRUE(graph.get_neighbors(id, 3).empty());
}

// ============================================================
// HNSWIndex integration tests
// ============================================================

class HNSWTest : public ::testing::Test {
protected:
    void SetUp() override {
        config.storage_type = StorageType::Float32;
        config.metric = DistanceMetric::L2;
        config.dimension = 64;
        config.M = 16;
        config.ef_construction = 200;
        config.ef_search = 100;
        config.max_elements = 10000;
        config.enable_wal = false;
    }

    IndexConfig config;
    std::mt19937 rng{42};

    std::vector<float> random_vector() {
        std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
        std::vector<float> vec(config.dimension);
        for (auto& v : vec) v = dist(rng);
        return vec;
    }
};

TEST_F(HNSWTest, CreateAndAdd) {
    HNSWIndex index(config);
    auto vec = random_vector();
    EXPECT_EQ(index.add(1, vec.data(), config.dimension), Status::Success);
    EXPECT_EQ(index.size(), 1);
}

TEST_F(HNSWTest, AddMultiple) {
    HNSWIndex index(config);
    for (idx_t i = 0; i < 100; ++i) {
        auto vec = random_vector();
        EXPECT_EQ(index.add(i, vec.data(), config.dimension), Status::Success);
    }
    EXPECT_EQ(index.size(), 100);
}

TEST_F(HNSWTest, SearchReturnsResults) {
    HNSWIndex index(config);
    // Add 1000 random vectors
    for (idx_t i = 0; i < 1000; ++i) {
        auto vec = random_vector();
        index.add(i, vec.data(), config.dimension);
    }

    // Search with a random query
    auto query = random_vector();
    auto results = index.search(query.data(), 10, 100);

    EXPECT_EQ(results.size(), 10);
    // Results should be sorted by distance (ascending)
    for (size_t i = 1; i < results.size(); ++i) {
        EXPECT_LE(results[i-1].second, results[i].second);
    }
}

TEST_F(HNSWTest, EmptyIndexSearch) {
    HNSWIndex index(config);
    auto query = random_vector();
    auto results = index.search(query.data(), 10, 100);
    EXPECT_TRUE(results.empty());
}

TEST_F(HNSWTest, DuplicateAdd) {
    HNSWIndex index(config);
    auto vec = random_vector();
    EXPECT_EQ(index.add(1, vec.data(), config.dimension), Status::Success);
    EXPECT_EQ(index.add(1, vec.data(), config.dimension), Status::AlreadyExists);
}

TEST_F(HNSWTest, SearchRecall) {
    // Small test: verify search returns the query vector itself when it's in the index
    HNSWIndex index(config);
    auto vec = random_vector();
    index.add(42, vec.data(), config.dimension);

    auto results = index.search(vec.data(), 5, 100);
    // The exact vector should be the #1 result with distance ~0
    EXPECT_FALSE(results.empty());
    EXPECT_EQ(results[0].first, 42);
    EXPECT_NEAR(results[0].second, 0.0f, 1e-4f);
}

// ============================================================
// HNSWIndex remove tests
// ============================================================

TEST_F(HNSWTest, RemoveSingleElement) {
    HNSWIndex index(config);
    auto vec = random_vector();
    index.add(42, vec.data(), config.dimension);
    EXPECT_EQ(index.size(), 1);

    EXPECT_EQ(index.remove(42), Status::Success);
    EXPECT_EQ(index.size(), 0);
}

TEST_F(HNSWTest, RemoveThenSearch) {
    HNSWIndex index(config);
    for (idx_t i = 0; i < 100; ++i) {
        auto vec = random_vector();
        index.add(i, vec.data(), config.dimension);
    }

    for (idx_t i = 0; i < 50; ++i) {
        EXPECT_EQ(index.remove(i), Status::Success);
    }
    EXPECT_EQ(index.size(), 50);

    auto query = random_vector();
    auto results = index.search(query.data(), 10, 100);
    EXPECT_EQ(results.size(), 10);
    for (const auto& [id, dist] : results) {
        EXPECT_GE(id, 50);
    }
}

TEST_F(HNSWTest, RemoveNonExistent) {
    HNSWIndex index(config);
    EXPECT_EQ(index.remove(999), Status::NotFound);
}
