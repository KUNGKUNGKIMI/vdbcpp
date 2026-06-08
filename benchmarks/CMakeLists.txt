include(FetchContent)
FetchContent_Declare(
    google_benchmark
    GIT_REPOSITORY https://github.com/google/benchmark.git
    GIT_TAG v1.8.3
)
# Disable Google Benchmark's own tests
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(google_benchmark)

add_executable(bench_vdb
    bench_main.cpp
    bench_hnsw.cpp
)

target_link_libraries(bench_vdb PRIVATE
    vdb_static
    benchmark::benchmark
)

target_include_directories(bench_vdb PRIVATE
    ${CMAKE_SOURCE_DIR}/src/include
)
