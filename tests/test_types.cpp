#include <gtest/gtest.h>
#include "vdb/types.h"

using namespace vdb;

TEST(TypesTest, ConfigDefaults) {
    IndexConfig config;
    EXPECT_EQ(config.storage_type, StorageType::Float32);
    EXPECT_EQ(config.metric, DistanceMetric::L2);
    EXPECT_EQ(config.dimension, 128);
    EXPECT_EQ(config.M, 16);
    EXPECT_EQ(config.ef_construction, 200);
    EXPECT_EQ(config.ef_search, 100);
    EXPECT_EQ(config.max_elements, 1000000);
    EXPECT_TRUE(config.enable_wal);
}

TEST(TypesTest, ConfigValidation) {
    IndexConfig config;
    EXPECT_EQ(config.validate(), Status::Success);

    config.dimension = 0;
    EXPECT_EQ(config.validate(), Status::InvalidArgument);
    config.dimension = 128;

    config.M = 0;
    EXPECT_EQ(config.validate(), Status::InvalidArgument);
    config.M = 16;

    config.ef_construction = 0;
    EXPECT_EQ(config.validate(), Status::InvalidArgument);
    config.ef_construction = 200;

    config.max_elements = 0;
    EXPECT_EQ(config.validate(), Status::InvalidArgument);
}

TEST(TypesTest, EnumConversion) {
    EXPECT_STREQ(storage_type_to_string(StorageType::Float32), "float32");
    EXPECT_STREQ(storage_type_to_string(StorageType::Int8), "int8");
    EXPECT_STREQ(storage_type_to_string(StorageType::Binary), "binary");
    EXPECT_STREQ(metric_to_string(DistanceMetric::L2), "L2");
    EXPECT_STREQ(metric_to_string(DistanceMetric::IP), "IP");
    EXPECT_STREQ(metric_to_string(DistanceMetric::Cosine), "Cosine");
    EXPECT_STREQ(metric_to_string(DistanceMetric::Hamming), "Hamming");
    EXPECT_STREQ(status_to_string(Status::Success), "Success");
    EXPECT_STREQ(status_to_string(Status::InvalidArgument), "InvalidArgument");
}

TEST(TypesTest, Constants) {
    EXPECT_EQ(kMaxDimension, 1024);
    EXPECT_EQ(kMaxM, 128);
    EXPECT_EQ(kAlignBytes, 64);
}
