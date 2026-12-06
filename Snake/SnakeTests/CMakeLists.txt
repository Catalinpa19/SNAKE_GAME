cmake_minimum_required(VERSION 3.24)
project(SnakeTests LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(GMOCK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../packages/gmock.1.11.0/lib/native" CACHE PATH "GoogleMock NuGet native directory")
if(NOT EXISTS "${GMOCK_ROOT}/src/gtest/gtest-all.cc")
    message(FATAL_ERROR "Restore SnakeTests/packages.config using NuGet, or set GMOCK_ROOT.")
endif()
add_library(snake_gmock STATIC "${GMOCK_ROOT}/src/gtest/gtest-all.cc" "${GMOCK_ROOT}/src/gmock/gmock-all.cc")
target_include_directories(snake_gmock PUBLIC "${GMOCK_ROOT}/include" PRIVATE "${GMOCK_ROOT}/src/gtest" "${GMOCK_ROOT}/src/gmock")
set(LOGIC "${CMAKE_CURRENT_SOURCE_DIR}/../SnakeLogic")
file(GLOB LOGIC_SOURCES CONFIGURE_DEPENDS "${LOGIC}/src/Game/*.cpp")
add_library(snake_logic STATIC ${LOGIC_SOURCES})
target_include_directories(snake_logic PUBLIC "${LOGIC}/api" PRIVATE "${LOGIC}/src/Game")
add_executable(SnakeTests
    main.cpp
    logic/BoardLogicTests.cpp
    logic/SnakeLogicTests.cpp
    logic/ClassicModeLogicTests.cpp
    logic/GameLogicTests.cpp
    logic/GameObserverTests.cpp
    logic/FactoryLogicTests.cpp
    logic/ProfileStoreTests.cpp
    logic/ProgressServiceTests.cpp
    logic/SkinServiceTests.cpp
    logic/AchievementServiceTests.cpp
    logic/GameModeRegistryTests.cpp
    logic/ServicesIntegrationTests.cpp
)
target_include_directories(SnakeTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(SnakeTests PRIVATE snake_gmock snake_logic)
if(MSVC)
    target_compile_options(SnakeTests PRIVATE /utf-8)
endif()
enable_testing()
include(GoogleTest)
gtest_discover_tests(SnakeTests)
