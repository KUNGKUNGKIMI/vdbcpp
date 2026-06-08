# VDB — Embeddable Vector Database Library

A production-grade HNSW vector database library written in C/C++17.

## Features

- **HNSW index** with real-time insert, search, and delete
- **Multiple vector types**: float32, int8 (scalar quantization), binary (Hamming)
- **Multiple distance metrics**: L2, IP, Cosine, Hamming
- **SIMD acceleration**: AVX2, AVX-512, ARM NEON + scalar fallback
- **Thread-safe**: concurrent reads, serialized writes (RWLock)
- **Persistence**: binary serialization + WAL for crash recovery
- **Pure C API**: easy to bind from other languages

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build
```

## Quick Start

```c
#include "vdb/vdb.h"

vdb_config_t config = {
    .storage_type = VDB_STORAGE_FLOAT32,
    .metric = VDB_METRIC_L2,
    .dimension = 128,
    .M = 16,
    .ef_construction = 200,
    .ef_search = 100,
    .max_elements = 1000000,
    .enable_wal = 1,
};

vdb_index_t* idx = vdb_create(&config);
float vec[128] = {0};  // your vector here
vdb_add(idx, 1, vec, 128);

int64_t ids[10];
float dists[10];
vdb_search(idx, query, 10, ids, dists);

vdb_destroy(idx);
```

## Example

Build and run the example:

```bash
cmake --build build -j$(nproc) --target basic_usage
./build/examples/basic_usage
```

## API Overview

| Function | Description |
|----------|-------------|
| `vdb_create(config)` | Create a new index with the given configuration |
| `vdb_destroy(index)` | Destroy an index and free all resources |
| `vdb_add(index, id, vector, dim)` | Insert or update a vector by ID |
| `vdb_search(index, query, k, ids, distances)` | Search for the k nearest neighbors |
| `vdb_remove(index, id)` | Remove a vector by ID |

### Configuration

| Field | Description |
|-------|-------------|
| `storage_type` | `VDB_STORAGE_FLOAT32`, `VDB_STORAGE_INT8`, or `VDB_STORAGE_BINARY` |
| `metric` | `VDB_METRIC_L2`, `VDB_METRIC_IP`, `VDB_METRIC_COSINE`, or `VDB_METRIC_HAMMING` |
| `dimension` | Vector dimensionality |
| `M` | HNSW graph degree (default: 16) |
| `ef_construction` | Graph construction quality (default: 200) |
| `ef_search` | Search quality / speed trade-off (default: 100) |
| `max_elements` | Maximum number of vectors |
| `enable_wal` | Enable write-ahead logging for crash recovery |

## Requirements

- C++17 compiler (GCC 8+, Clang 7+, MSVC 2019+)
- CMake 3.15+
- Google Test (for tests)
- Google Benchmark (for benchmarks)
