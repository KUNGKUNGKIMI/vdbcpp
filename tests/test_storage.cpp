#include <gtest/gtest.h>
#include "vdb/storage.h"
#include <vector>

using namespace vdb;

TEST(StorageTest, AddAndRetrieveFloat32) {
    VectorStorage storage(StorageType::Float32, 128, 1000);
    std::vector<float> vec(128, 1.0f);
    
    EXPECT_EQ(storage.add_vector(1, vec.data(), 128), Status::Success);
    EXPECT_TRUE(storage.contains(1));
    EXPECT_EQ(storage.size(), 1);

    const float* retrieved = storage.get_vector(1);
    ASSERT_NE(retrieved, nullptr);
    EXPECT_FLOAT_EQ(retrieved[0], 1.0f);
    EXPECT_FLOAT_EQ(retrieved[127], 1.0f);
}

TEST(StorageTest, DuplicateID) {
    VectorStorage storage(StorageType::Float32, 128, 1000);
    std::vector<float> vec(128, 0.0f);
    EXPECT_EQ(storage.add_vector(1, vec.data(), 128), Status::Success);
    EXPECT_EQ(storage.add_vector(1, vec.data(), 128), Status::AlreadyExists);
}

TEST(StorageTest, RemoveAndRecheck) {
    VectorStorage storage(StorageType::Float32, 128, 1000);
    std::vector<float> vec(128, 0.5f);
    storage.add_vector(42, vec.data(), 128);
    EXPECT_TRUE(storage.contains(42));
    EXPECT_EQ(storage.remove_vector(42), Status::Success);
    EXPECT_FALSE(storage.contains(42));
    EXPECT_EQ(storage.get_vector(42), nullptr);
}

TEST(StorageTest, TypeMismatch) {
    VectorStorage storage(StorageType::Int8, 128, 1000);
    std::vector<float> vec(128, 1.0f);
    EXPECT_EQ(storage.add_vector(1, vec.data(), 128), Status::InvalidArgument);
}

TEST(StorageTest, DimensionMismatch) {
    VectorStorage storage(StorageType::Float32, 128, 1000);
    std::vector<float> vec(64, 1.0f);
    EXPECT_EQ(storage.add_vector(1, vec.data(), 64), Status::DimensionMismatch);
}

TEST(StorageTest, AddInt8) {
    VectorStorage storage(StorageType::Int8, 128, 1000);
    std::vector<int8_t> vec(128, 42);
    EXPECT_EQ(storage.add_vector_int8(1, vec.data(), 128), Status::Success);
    const int8_t* retrieved = storage.get_vector_int8(1);
    ASSERT_NE(retrieved, nullptr);
    EXPECT_EQ(retrieved[0], 42);
}

TEST(StorageTest, ClearAndReuse) {
    VectorStorage storage(StorageType::Float32, 128, 1000);
    std::vector<float> vec(128, 1.0f);
    storage.add_vector(1, vec.data(), 128);
    storage.clear();
    EXPECT_EQ(storage.size(), 0);
    EXPECT_FALSE(storage.contains(1));
    EXPECT_EQ(storage.add_vector(1, vec.data(), 128), Status::Success);
}
