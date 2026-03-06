cmake_minimum_required(VERSION 3.10)

project("logger")

option(BUILD_TESTS "Build logger example programs" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_library(logger src/logger.cpp src/concurrentQueue.hpp)

target_include_directories(logger
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/
)

if(BUILD_TESTS)
    add_subdirectory(tests)
endif()