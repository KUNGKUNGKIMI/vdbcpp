cmake_minimum_required(VERSION 3.15 FATAL_ERROR)
project(vdb VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Options
option(VDB_BUILD_TESTS "Build tests" ON)
option(VDB_BUILD_BENCHMARKS "Build benchmarks" ON)
option(VDB_BUILD_EXAMPLES "Build examples" ON)

# SIMD targets (each gets separate compile flags)
option(VDB_WITH_AVX2 "Build with AVX2 support" ON)
option(VDB_WITH_AVX512 "Build with AVX-512 support" ON)
option(VDB_WITH_NEON "Build with ARM NEON support" ON)

add_subdirectory(src)

if(VDB_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(VDB_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

if(VDB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
