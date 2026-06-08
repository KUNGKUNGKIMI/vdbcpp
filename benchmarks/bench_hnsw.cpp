#include <benchmark/benchmark.h>
#include "vdb/hnsw.h"
#include <random>
#include <vector>

using namespace vdb;

static std::vector<float> random_vector(size_t dim, std::mt19937& rng) {
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    std::vector<float> vec(dim);
    for (auto& v : vec) v = dist(rng);
    return vec;
}

static IndexConfig make_config() {
    IndexConfig cfg;
    cfg.storage_type = StorageType::Float32;
    cfg.metric = DistanceMetric::L2;
    cfg.dimension = 128;
    cfg.M = 16;
    cfg.ef_construction = 200;
    cfg.ef_search = 100;
    cfg.max_elements = 100000;
    cfg.enable_wal = false;
    return cfg;
}

// Insert benchmark
static void BM_Insert(benchmark::State& state) {
    auto config = make_config();
    std::mt19937 rng(42);
    
    for (auto _ : state) {
        state.PauseTiming();
        HNSWIndex index(config);
        std::vector<std::vector<float>> vecs;
        for (int i = 0; i < state.range(0); ++i) {
            vecs.push_back(random_vector(config.dimension, rng));
        }
        state.ResumeTiming();
        
        for (int i = 0; i < state.range(0); ++i) {
            index.add(i, vecs[i].data(), config.dimension);
        }
    }
    
    state.SetItemsProcessed(state.iterations() * state.range(0));
    state.counters["inserts_per_sec"] = benchmark::Counter(
        state.items_processed(), benchmark::Counter::kIsRate);
}
BENCHMARK(BM_Insert)->Arg(100)->Arg(1000)->Arg(10000)->Unit(benchmark::kMillisecond);

// Search benchmark
static void BM_Search(benchmark::State& state) {
    auto config = make_config();
    std::mt19937 rng(42);
    
    HNSWIndex index(config);
    // Add vectors
    for (int i = 0; i < state.range(0); ++i) {
        auto vec = random_vector(config.dimension, rng);
        index.add(i, vec.data(), config.dimension);
    }
    
    std::vector<std::vector<float>> queries;
    for (int i = 0; i < 10; ++i) {
        queries.push_back(random_vector(config.dimension, rng));
    }
    
    size_t ef = state.range(1);
    index.set_ef_search(ef);
    int query_idx = 0;
    
    for (auto _ : state) {
        auto& q = queries[query_idx % queries.size()];
        auto results = index.search(q.data(), 10, ef);
        benchmark::DoNotOptimize(results);
        query_idx++;
    }
    
    state.SetItemsProcessed(state.iterations());
    state.counters["queries_per_sec"] = benchmark::Counter(
        state.items_processed(), benchmark::Counter::kIsRate);
}

BENCHMARK(BM_Search)->Args({1000, 100})->Args({10000, 100})->Args({10000, 200})
    ->Unit(benchmark::kMicrosecond);

// Ef search comparison
static void BM_SearchEfComparison(benchmark::State& state) {
    auto config = make_config();
    std::mt19937 rng(42);
    
    HNSWIndex index(config);
    for (int i = 0; i < 10000; ++i) {
        auto vec = random_vector(config.dimension, rng);
        index.add(i, vec.data(), config.dimension);
    }
    
    auto query = random_vector(config.dimension, rng);
    size_t ef = state.range(0);
    
    for (auto _ : state) {
        auto results = index.search(query.data(), 10, ef);
        benchmark::DoNotOptimize(results);
    }
}
BENCHMARK(BM_SearchEfComparison)->Arg(10)->Arg(50)->Arg(100)->Arg(200)->Arg(500)
    ->Unit(benchmark::kMicrosecond);
