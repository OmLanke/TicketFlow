cmake_minimum_required(VERSION 3.25)
project(search-service VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

find_package(Drogon REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(spdlog REQUIRED)
find_package(libpqxx REQUIRED)
find_package(prometheus-cpp REQUIRED)
find_package(GTest REQUIRED)

find_package(PkgConfig)
pkg_check_modules(RDKAFKA IMPORTED_TARGET rdkafka++)

set(SOURCES
    src/main.cpp
    src/config/Config.cpp
    src/utils/Logger.cpp
    src/utils/Metrics.cpp
    src/utils/Tracer.cpp
    src/models/Event.cpp
    src/models/SearchResult.cpp
    src/algorithms/Trie.cpp
    src/algorithms/InvertedIndex.cpp
    src/algorithms/BM25.cpp
    src/algorithms/Levenshtein.cpp
    src/algorithms/Ngram.cpp
    src/kafka/KafkaConsumer.cpp
    src/kafka/KafkaProducer.cpp
    src/repositories/SearchRepository.cpp
    src/services/SearchIndex.cpp
    src/services/SearchService.cpp
    src/controllers/SearchController.cpp
    src/controllers/HealthController.cpp
)

set(HEADERS
    src/config/Config.h
    src/utils/Logger.h
    src/utils/Metrics.h
    src/utils/Tracer.h
    src/models/Event.h
    src/models/SearchResult.h
    src/algorithms/Trie.h
    src/algorithms/InvertedIndex.h
    src/algorithms/BM25.h
    src/algorithms/Levenshtein.h
    src/algorithms/Ngram.h
    src/kafka/KafkaConsumer.h
    src/kafka/KafkaProducer.h
    src/repositories/SearchRepository.h
    src/services/SearchIndex.h
    src/services/SearchService.h
    src/controllers/SearchController.h
    src/controllers/HealthController.h
)

add_library(search_service_lib STATIC ${SOURCES} ${HEADERS})

target_include_directories(search_service_lib PUBLIC src)
target_link_libraries(search_service_lib PUBLIC
    Drogon::Drogon
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    libpqxx::pqxx
    prometheus-cpp::core
    prometheus-cpp::pull
)

if(RDKAFKA_FOUND)
    target_link_libraries(search_service_lib PUBLIC PkgConfig::RDKAFKA)
else()
    find_library(RDKAFKA_LIB rdkafka++ REQUIRED)
    target_link_libraries(search_service_lib PUBLIC ${RDKAFKA_LIB})
    target_include_directories(search_service_lib PUBLIC /opt/homebrew/include)
endif()

target_compile_options(search_service_lib PRIVATE -Wall -Wextra)

add_executable(search-service src/main.cpp)
target_link_libraries(search-service PRIVATE search_service_lib)

add_subdirectory(src/tests)
