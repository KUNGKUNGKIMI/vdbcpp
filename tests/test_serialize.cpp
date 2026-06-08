#include <gtest/gtest.h>
#include "vdb/hnsw.h"
#include "vdb/serialize.h"
#include <random>
#include <cstdio>

using namespace vdb;

class SerializeTest : public ::testing::Test {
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

    std::vector<float> random_vec() {
        std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
        std::vector<float> vec(config.dimension);
        for (auto& v : vec) v = dist(rng);
        return vec;
    }

    IndexConfig config;
    std::mt19937 rng{42};
};

TEST_F(SerializeTest, SaveAndLoadRoundtrip) {
    HNSWIndex index1(config);
    for (idx_t i = 0; i < 100; ++i) {
        auto v = random_vec();
        EXPECT_EQ(index1.add(i, v.data(), config.dimension), Status::Success);
    }
    EXPECT_EQ(index1.size(), 100);

    EXPECT_EQ(index1.save("/tmp/test_vdb_save.vdb"), Status::Success);

    HNSWIndex index2(config);
    EXPECT_EQ(index2.load("/tmp/test_vdb_save.vdb"), Status::Success);
    EXPECT_EQ(index2.size(), 100);

    auto query = random_vec();
    auto r1 = index1.search(query.data(), 10, 100);
    auto r2 = index2.search(query.data(), 10, 100);

    EXPECT_EQ(r1.size(), r2.size());
    for (size_t i = 0; i < r1.size() && i < r2.size(); ++i) {
        EXPECT_EQ(r1[i].first, r2[i].first);
        EXPECT_FLOAT_EQ(r1[i].second, r2[i].second);
    }

    std::remove("/tmp/test_vdb_save.vdb");
}

TEST_F(SerializeTest, FileNotFound) {
    HNSWIndex index(config);
    EXPECT_EQ(index.load("/tmp/nonexistent_file_xyz.vdb"), Status::IOError);
}

TEST_F(SerializeTest, BadMagic) {
    HNSWIndex index(config);
    auto v = random_vec();
    index.add(0, v.data(), config.dimension);
    index.save("/tmp/test_vdb_badmagic.vdb");

    FILE* f = fopen("/tmp/test_vdb_badmagic.vdb", "r+b");
    ASSERT_NE(f, nullptr);
    char bad = 'X';
    fwrite(&bad, 1, 1, f);
    fclose(f);

    HNSWIndex index2(config);
    EXPECT_EQ(index2.load("/tmp/test_vdb_badmagic.vdb"), Status::Corrupted);

    std::remove("/tmp/test_vdb_badmagic.vdb");
}

TEST_F(SerializeTest, EmptyIndexSaveLoad) {
    HNSWIndex index1(config);
    EXPECT_EQ(index1.size(), 0);
    EXPECT_EQ(index1.save("/tmp/test_vdb_empty.vdb"), Status::Success);

    HNSWIndex index2(config);
    EXPECT_EQ(index2.load("/tmp/test_vdb_empty.vdb"), Status::Success);
    EXPECT_EQ(index2.size(), 0);

    std::remove("/tmp/test_vdb_empty.vdb");
}

TEST_F(SerializeTest, RoundtripHeader) {
    const char* test_path = "/tmp/test_vdb_header.vdb";

    IndexConfig cfg;
    cfg.storage_type = StorageType::Float32;
    cfg.metric = DistanceMetric::Cosine;
    cfg.dimension = 256;
    cfg.M = 32;
    cfg.ef_construction = 300;
    cfg.ef_search = 150;
    cfg.max_elements = 50000;

    FILE* f = fopen(test_path, "wb");
    ASSERT_NE(f, nullptr);
    EXPECT_EQ(write_header(f, cfg, 42), Status::Success);
    fclose(f);

    f = fopen(test_path, "rb");
    ASSERT_NE(f, nullptr);
    IndexConfig cfg2;
    size_t wal_lsn = 0;
    EXPECT_EQ(read_header(f, cfg2, wal_lsn), Status::Success);
    fclose(f);

    EXPECT_EQ(cfg2.storage_type, cfg.storage_type);
    EXPECT_EQ(cfg2.metric, cfg.metric);
    EXPECT_EQ(cfg2.dimension, cfg.dimension);
    EXPECT_EQ(cfg2.M, cfg.M);
    EXPECT_EQ(cfg2.ef_construction, cfg.ef_construction);
    EXPECT_EQ(cfg2.ef_search, cfg.ef_search);
    EXPECT_EQ(cfg2.max_elements, cfg.max_elements);
    EXPECT_EQ(wal_lsn, 42);

    std::remove(test_path);
}

TEST_F(SerializeTest, ChecksumDetectsCorruption) {
    IndexConfig cfg;
    cfg.dimension = 128;
    cfg.M = 32;

    FileHeader header;
    config_to_header(cfg, 0, header);
    uint32_t cs1 = compute_checksum(header);
    header.checksum = cs1;

    header.dimension = 256;
    uint32_t cs2 = compute_checksum(header);
    EXPECT_NE(cs1, cs2);
}
