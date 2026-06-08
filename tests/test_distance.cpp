#include <gtest/gtest.h>
#include "vdb/distance.h"
#include <vector>
#include <cmath>

using namespace vdb;

class DistanceTest : public ::testing::Test {
protected:
    void SetUp() override {
        a_f32 = {1.0f, 2.0f, 3.0f};
        b_f32 = {4.0f, 5.0f, 6.0f};
        c_f32 = {1.0f, 0.0f, 0.0f};
        d_f32 = {0.0f, 1.0f, 0.0f};

        a_i8 = {1, 2, 3};
        b_i8 = {4, 5, 6};

        a_bin = {0b10101010, 0b11110000};
        b_bin = {0b01010101, 0b00001111};
    }

    std::vector<float> a_f32, b_f32, c_f32, d_f32;
    std::vector<int8_t> a_i8, b_i8;
    std::vector<uint8_t> a_bin, b_bin;
};

TEST_F(DistanceTest, L2Float32) {
    auto dist = create_distance(DistanceMetric::L2);
    ASSERT_NE(dist, nullptr);

    float result = dist->compute(a_f32.data(), b_f32.data(), 3);
    EXPECT_NEAR(result, std::sqrt(27.0f), 1e-5f);

    result = dist->compute(a_f32.data(), a_f32.data(), 3);
    EXPECT_NEAR(result, 0.0f, 1e-6f);
}

TEST_F(DistanceTest, L2Int8) {
    auto dist = create_distance(DistanceMetric::L2);
    ASSERT_NE(dist, nullptr);
    float result = dist->compute_int8(a_i8.data(), b_i8.data(), 3);
    EXPECT_NEAR(result, std::sqrt(27.0f), 1e-5f);
}

TEST_F(DistanceTest, IPFloat32) {
    auto dist = create_distance(DistanceMetric::IP);
    ASSERT_NE(dist, nullptr);

    float result = dist->compute(a_f32.data(), b_f32.data(), 3);
    EXPECT_NEAR(result, -32.0f, 1e-5f);

    result = dist->compute(a_f32.data(), a_f32.data(), 3);
    EXPECT_NEAR(result, -14.0f, 1e-5f);
}

TEST_F(DistanceTest, CosineFloat32) {
    auto dist = create_distance(DistanceMetric::Cosine);
    ASSERT_NE(dist, nullptr);

    float result = dist->compute(c_f32.data(), d_f32.data(), 3);
    EXPECT_NEAR(result, 1.0f, 1e-5f);

    result = dist->compute(c_f32.data(), c_f32.data(), 3);
    EXPECT_NEAR(result, 0.0f, 1e-5f);
}

TEST_F(DistanceTest, HammingBinary) {
    auto dist = create_distance(DistanceMetric::Hamming);
    ASSERT_NE(dist, nullptr);

    // Both bytes fully inverted: 0b10101010 XOR 0b01010101 = 8 bits
    //                          0b11110000 XOR 0b00001111 = 8 bits → 16 total
    int result = dist->compute_binary(a_bin.data(), b_bin.data(), 2);
    EXPECT_EQ(result, 16);

    result = dist->compute_binary(a_bin.data(), a_bin.data(), 2);
    EXPECT_EQ(result, 0);
}

TEST_F(DistanceTest, FactoryReturnsCorrectType) {
    EXPECT_NE(dynamic_cast<L2Distance*>(create_distance(DistanceMetric::L2).get()), nullptr);
    EXPECT_NE(dynamic_cast<IPDistance*>(create_distance(DistanceMetric::IP).get()), nullptr);
    EXPECT_NE(dynamic_cast<CosineDistance*>(create_distance(DistanceMetric::Cosine).get()), nullptr);
    EXPECT_NE(dynamic_cast<HammingDistance*>(create_distance(DistanceMetric::Hamming).get()), nullptr);
}

TEST_F(DistanceTest, NormalizeVector) {
    std::vector<float> vec = {3.0f, 4.0f, 0.0f};
    normalize_vector(vec.data(), 3);
    EXPECT_NEAR(vec[0], 0.6f, 1e-6f);
    EXPECT_NEAR(vec[1], 0.8f, 1e-6f);
    EXPECT_NEAR(vec[2], 0.0f, 1e-6f);

    float norm = std::sqrt(vec[0]*vec[0] + vec[1]*vec[1] + vec[2]*vec[2]);
    EXPECT_NEAR(norm, 1.0f, 1e-6f);
}
