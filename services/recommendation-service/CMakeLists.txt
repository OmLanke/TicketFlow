cmake_minimum_required(VERSION 3.25)
project(recommendation-service VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

find_package(Drogon REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(spdlog REQUIRED)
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
    src/models/UserProfile.cpp
    src/models/Recommendation.cpp
    src/models/Interaction.cpp
    src/algorithms/SimilarityCalculator.cpp
    src/algorithms/PopularityRanker.cpp
    src/algorithms/HybridRanker.cpp
    src/services/ContentBasedFilter.cpp
    src/services/CollaborativeFilter.cpp
    src/services/RecommendationService.cpp
    src/kafka/KafkaConsumer.cpp
    src/kafka/KafkaProducer.cpp
    src/repositories/RecommendationRepository.cpp
    src/controllers/RecommendationController.cpp
    src/controllers/HealthController.cpp
)

set(HEADERS
    src/config/Config.h
    src/utils/Logger.h
    src/utils/Metrics.h
    src/utils/Tracer.h
    src/models/Event.h
    src/models/UserProfile.h
    src/models/Recommendation.h
    src/models/Interaction.h
    src/algorithms/SimilarityCalculator.h
    src/algorithms/PopularityRanker.h
    src/algorithms/HybridRanker.h
    src/services/ContentBasedFilter.h
    src/services/CollaborativeFilter.h
    src/services/RecommendationService.h
    src/kafka/KafkaConsumer.h
    src/kafka/KafkaProducer.h
    src/repositories/RecommendationRepository.h
    src/controllers/RecommendationController.h
    src/controllers/HealthController.h
)

add_library(recommendation_service_lib STATIC ${SOURCES} ${HEADERS})

target_include_directories(recommendation_service_lib PUBLIC src)
target_link_libraries(recommendation_service_lib PUBLIC
    Drogon::Drogon
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    prometheus-cpp::core
    prometheus-cpp::pull
)

if(RDKAFKA_FOUND)
    target_link_libraries(recommendation_service_lib PUBLIC PkgConfig::RDKAFKA)
else()
    find_library(RDKAFKA_LIB rdkafka++ REQUIRED)
    target_link_libraries(recommendation_service_lib PUBLIC ${RDKAFKA_LIB})
    target_include_directories(recommendation_service_lib PUBLIC /opt/homebrew/include)
endif()

target_compile_options(recommendation_service_lib PRIVATE -Wall -Wextra)

add_executable(recommendation-service src/main.cpp)
target_link_libraries(recommendation-service PRIVATE recommendation_service_lib)

add_subdirectory(src/tests)
