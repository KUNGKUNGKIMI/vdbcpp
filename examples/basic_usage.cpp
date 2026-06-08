#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <random>
#include "vdb/vdb.h"

int main() {
    printf("VDB Vector Database Example\n");
    printf("==========================\n\n");

    // Create configuration
    vdb_config_t config;
    config.storage_type = VDB_STORAGE_FLOAT32;
    config.metric = VDB_METRIC_L2;
    config.dimension = 128;
    config.M = 16;
    config.ef_construction = 200;
    config.ef_search = 100;
    config.max_elements = 10000;
    config.enable_wal = 0;

    // Create index
    vdb_index_t* idx = vdb_create(&config);
    if (!idx) {
        fprintf(stderr, "Failed to create index\n");
        return 1;
    }

    // Add random vectors
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    const int num_vectors = 1000;
    const int dim = 128;

    printf("Adding %d random vectors...\n", num_vectors);
    for (int64_t i = 0; i < num_vectors; ++i) {
        float vec[128];
        for (int j = 0; j < dim; ++j) {
            vec[j] = dist(rng);
        }

        int ret = vdb_add(idx, i, vec, dim);
        if (ret != VDB_SUCCESS) {
            fprintf(stderr, "Failed to add vector %ld (error %d)\n", i, ret);
        }
    }

    printf("Index size: %zu vectors\n", vdb_size(idx));

    // Search
    printf("\nSearching for nearest neighbors...\n");
    float query[128];
    for (int j = 0; j < dim; ++j) {
        query[j] = dist(rng);
    }

    const size_t k = 5;
    int64_t ids[5];
    float distances[5];

    int result_count = vdb_search(idx, query, k, ids, distances);
    printf("Top %d results:\n", result_count);
    for (int i = 0; i < result_count; ++i) {
        printf("  ID %5ld  distance = %8.4f\n", ids[i], distances[i]);
    }

    // Save
    printf("\nSaving index to /tmp/vdb_example.vdb...\n");
    int ret = vdb_save(idx, "/tmp/vdb_example.vdb");
    if (ret == VDB_SUCCESS) {
        printf("Save successful!\n");
    } else {
        printf("Save failed with error %d\n", ret);
    }

    // Cleanup
    vdb_destroy(idx);
    printf("\nDone.\n");

    return 0;
}
