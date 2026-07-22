set(TEST_SOURCES
    main.cpp
    TrieTest.cpp
    InvertedIndexTest.cpp
    BM25Test.cpp
    LevenshteinTest.cpp
    NgramTest.cpp
    SearchServiceTest.cpp
)

add_executable(search_service_tests ${TEST_SOURCES})

target_link_libraries(search_service_tests PRIVATE
    search_service_lib
    GTest::gtest
    GTest::gtest_main
)

target_include_directories(search_service_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)

include(GoogleTest)
gtest_discover_tests(search_service_tests)
