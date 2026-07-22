cmake_minimum_required(VERSION 3.25)
project(pricing-service VERSION 1.0.0 LANGUAGES CXX)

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
    src/models/PriceRequest.cpp
    src/models/PriceResponse.cpp
    src/models/PricingRule.cpp
    src/models/PricingStatistics.cpp
    src/algorithms/PricingFormula.cpp
    src/kafka/KafkaConsumer.cpp
    src/kafka/KafkaProducer.cpp
    src/repositories/PricingRepository.cpp
    src/services/PricingService.cpp
    src/controllers/PricingController.cpp
    src/controllers/HealthController.cpp
)

set(HEADERS
    src/config/Config.h
    src/utils/Logger.h
    src/utils/Metrics.h
    src/utils/Tracer.h
    src/models/PriceRequest.h
    src/models/PriceResponse.h
    src/models/PricingRule.h
    src/models/PricingStatistics.h
    src/algorithms/PricingFormula.h
    src/kafka/KafkaConsumer.h
    src/kafka/KafkaProducer.h
    src/repositories/PricingRepository.h
    src/services/PricingService.h
    src/controllers/PricingController.h
    src/controllers/HealthController.h
)

add_library(pricing_service_lib STATIC ${SOURCES} ${HEADERS})

target_include_directories(pricing_service_lib PUBLIC src)
target_link_libraries(pricing_service_lib PUBLIC
    Drogon::Drogon
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    prometheus-cpp::core
    prometheus-cpp::pull
)

if(RDKAFKA_FOUND)
    target_link_libraries(pricing_service_lib PUBLIC PkgConfig::RDKAFKA)
else()
    find_library(RDKAFKA_LIB rdkafka++ REQUIRED)
    target_link_libraries(pricing_service_lib PUBLIC ${RDKAFKA_LIB})
    target_include_directories(pricing_service_lib PUBLIC /opt/homebrew/include)
endif()

target_compile_options(pricing_service_lib PRIVATE -Wall -Wextra)

add_executable(pricing-service src/main.cpp)
target_link_libraries(pricing-service PRIVATE pricing_service_lib)

add_subdirectory(src/tests)
