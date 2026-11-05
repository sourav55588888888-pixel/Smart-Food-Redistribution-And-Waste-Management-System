cmake_minimum_required(VERSION 3.16)
project(FoodBridge VERSION 2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(foodbridge_engine STATIC
    backend/src/services/food_service.cpp
    backend/src/domain/relationships.cpp
    backend/src/app/seed.cpp
    backend/src/app/demo.cpp
    backend/src/app/config.cpp)
target_include_directories(foodbridge_engine PUBLIC backend/include)
target_include_directories(foodbridge_engine SYSTEM PUBLIC backend/vendor)

add_executable(foodbridge
    backend/src/main.cpp
    backend/src/http/server.cpp
    backend/src/http/foods_routes.cpp
    backend/src/http/ngos_routes.cpp
    backend/src/http/orders_routes.cpp
    backend/src/http/prediction_routes.cpp
    backend/src/http/graph_routes.cpp
    backend/src/http/dashboard_routes.cpp)
target_link_libraries(foodbridge PRIVATE foodbridge_engine)
# Share expensive header parsing in normal builds. Disable for independent-TU checks.
option(FOODBRIDGE_UNITY_BUILD "Batch server compilation for faster builds" ON)
set_target_properties(foodbridge PROPERTIES UNITY_BUILD ${FOODBRIDGE_UNITY_BUILD} UNITY_BUILD_BATCH_SIZE 16)
if(WIN32)
    target_compile_definitions(foodbridge PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(foodbridge PRIVATE ws2_32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(foodbridge PRIVATE Threads::Threads)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(foodbridge PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(foodbridge_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()
enable_testing()
add_executable(engine_tests tests/engine_tests.cpp)
target_link_libraries(engine_tests PRIVATE foodbridge_engine)
add_test(NAME engine COMMAND engine_tests)
add_executable(regression_tests tests/regression_tests.cpp)
target_link_libraries(regression_tests PRIVATE foodbridge_engine)
add_test(NAME regression COMMAND regression_tests)
