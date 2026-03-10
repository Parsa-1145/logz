cmake_minimum_required(VERSION 3.10)

project("LogZ")

option(LOGZ_BUILD_TESTS "Build logz example programs" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_library(logz src/logger.cpp)

target_include_directories(logz
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/
)

if(LOGZ_BUILD_TESTS)
    add_subdirectory(tests)
endif()