set(VDB_SOURCES
    distance_scalar.cpp
    distance_dispatch.cpp
    simd_detect.cpp
    storage.cpp
    hnsw_graph.cpp
    hnsw_insert.cpp
    hnsw_search.cpp
    hnsw_remove.cpp
    concurrent.cpp
    pool.cpp
    serialize.cpp
    wal.cpp
    recovery.cpp
    vdb_api.cpp
)

set(VDB_PUBLIC_HEADERS
    include/vdb/vdb.h
    include/vdb/types.h
    include/vdb/distance.h
    include/vdb/distance_factory.h
    include/vdb/simd.h
    include/vdb/storage.h
    include/vdb/hnsw.h
    include/vdb/hnsw_graph.h
    include/vdb/concurrent.h
    include/vdb/pool.h
    include/vdb/serialize.h
    include/vdb/wal.h
)

# Common include directories
set(VDB_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Shared library
add_library(vdb SHARED ${VDB_SOURCES})
target_include_directories(vdb PUBLIC ${VDB_INCLUDE_DIRS})
target_compile_definitions(vdb PRIVATE VDB_BUILD=1)

# Static library
add_library(vdb_static STATIC ${VDB_SOURCES})
target_include_directories(vdb_static PUBLIC ${VDB_INCLUDE_DIRS})
target_compile_definitions(vdb_static PRIVATE VDB_BUILD=1)

# SIMD object libraries (compiled separately with arch flags)
if(VDB_WITH_AVX2)
    add_library(vdb_avx2 OBJECT distance_avx2.cpp)
    target_include_directories(vdb_avx2 PRIVATE ${VDB_INCLUDE_DIRS})
    target_compile_options(vdb_avx2 PRIVATE -mavx2 -mfma)
    target_compile_definitions(vdb_avx2 PRIVATE VDB_BUILD=1 VDB_WITH_AVX2=1)
endif()

if(VDB_WITH_AVX512)
    add_library(vdb_avx512 OBJECT distance_avx512.cpp)
    target_include_directories(vdb_avx512 PRIVATE ${VDB_INCLUDE_DIRS})
    target_compile_options(vdb_avx512 PRIVATE -mavx512f -mavx512bw -mavx512dq)
    target_compile_definitions(vdb_avx512 PRIVATE VDB_BUILD=1 VDB_WITH_AVX512=1)
endif()

if(VDB_WITH_NEON AND (CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|ARM64|arm"))
    add_library(vdb_neon OBJECT distance_neon.cpp)
    target_include_directories(vdb_neon PRIVATE ${VDB_INCLUDE_DIRS})
    target_compile_options(vdb_neon PRIVATE -march=armv8-a+simd)
    target_compile_definitions(vdb_neon PRIVATE VDB_BUILD=1 VDB_WITH_NEON=1)
endif()

# Install
include(GNUInstallDirs)
install(TARGETS vdb vdb_static
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(FILES ${VDB_PUBLIC_HEADERS} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/vdb)
