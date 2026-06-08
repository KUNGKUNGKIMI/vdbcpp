#ifndef VDB_VDB_H
#define VDB_VDB_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

/* Storage type enum */
#define VDB_STORAGE_FLOAT32 0
#define VDB_STORAGE_INT8    1
#define VDB_STORAGE_BINARY  2

/* Distance metric enum */
#define VDB_METRIC_L2      0
#define VDB_METRIC_IP      1
#define VDB_METRIC_COSINE  2
#define VDB_METRIC_HAMMING 3

/* Status codes */
#define VDB_SUCCESS        0
#define VDB_ERROR         -1
#define VDB_INVALID_ARG   -2
#define VDB_OOM           -3
#define VDB_NOT_FOUND     -4
#define VDB_EXISTS        -5
#define VDB_CORRUPTED     -6
#define VDB_NOT_SUPPORTED -7
#define VDB_IO_ERROR      -8

/* Opaque handle */
typedef struct vdb_index vdb_index_t;

/* Configuration structure */
typedef struct {
    int storage_type;       /* 0=Float32, 1=Int8, 2=Binary */
    int metric;             /* 0=L2, 1=IP, 2=Cosine, 3=Hamming */
    size_t dimension;       /* vector dimension */
    size_t M;               /* HNSW parameter: max neighbors */
    size_t ef_construction; /* HNSW parameter: build search width */
    size_t ef_search;       /* HNSW parameter: query search width */
    size_t max_elements;    /* maximum number of vectors */
    int enable_wal;         /* enable write-ahead logging */
} vdb_config_t;

/* Create a new index */
vdb_index_t* vdb_create(const vdb_config_t* config);

/* Destroy an index */
void vdb_destroy(vdb_index_t* index);

/* Add a float32 vector */
int vdb_add(vdb_index_t* idx, int64_t id, const float* vec, size_t dim);

/* Add an int8 vector */
int vdb_add_int8(vdb_index_t* idx, int64_t id, const int8_t* vec, size_t dim);

/* Add a binary vector */
int vdb_add_binary(vdb_index_t* idx, int64_t id, const uint8_t* vec, size_t bytes);

/* Search for k nearest neighbors */
int vdb_search(vdb_index_t* idx, const float* query, size_t k,
               int64_t* ids, float* distances);

/* Remove a vector by ID */
int vdb_remove(vdb_index_t* idx, int64_t id);

/* Save index to file */
int vdb_save(vdb_index_t* idx, const char* path);

/* Load index from file */
vdb_index_t* vdb_load(const char* path);

/* Open index with optional recovery */
vdb_index_t* vdb_open(const char* path, int recover);

/* Get number of vectors in index */
size_t vdb_size(vdb_index_t* idx);

/* Set ef_search parameter */
void vdb_set_ef_search(vdb_index_t* idx, size_t ef);

/* Set ef_construction parameter */
void vdb_set_ef_construction(vdb_index_t* idx, size_t ef);

/* Clear all data from index */
int vdb_clear(vdb_index_t* idx);

#ifdef __cplusplus
}
#endif

#endif /* VDB_VDB_H */
