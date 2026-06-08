find_package(GTest REQUIRED)

add_executable(test_vdb
    test_main.cpp
    test_types.cpp
    test_distance.cpp
    test_concurrent.cpp
    test_storage.cpp
    test_hnsw.cpp
    test_serialize.cpp
    test_integration.cpp
)

target_link_libraries(test_vdb PRIVATE
    vdb_static
    GTest::GTest
    GTest::Main
)

target_include_directories(test_vdb PRIVATE
    ${CMAKE_SOURCE_DIR}/src/include
)

gtest_discover_tests(test_vdb)
