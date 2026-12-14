cmake_minimum_required(VERSION 3.14)
project(ConcurrentHashMap LANGUAGES CXX)

# Set C++ standard requirements
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find required packages
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()
find_package(Threads REQUIRED)

# Basic Demo executable
add_executable(demo_basic 
    demo_basic.cpp
)
target_link_libraries(demo_basic 
    PRIVATE 
    Threads::Threads
)

# Advanced Demo executable
add_executable(demo_advanced 
    demo_advanced.cpp
)
target_link_libraries(demo_advanced 
    PRIVATE 
    Threads::Threads
)

# Google Test executable
add_executable(ConcurrentHashMapTest 
    ConcurrentHashMapTest.cpp
)
target_link_libraries(ConcurrentHashMapTest 
    PRIVATE 
    GTest::gtest 
    GTest::gtest_main 
    Threads::Threads
)

enable_testing()
add_test(NAME ConcurrentHashMapTest COMMAND ConcurrentHashMapTest)