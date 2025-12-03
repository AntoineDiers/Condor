cmake_minimum_required(VERSION 3.15)
project(hmi_bridge)

set (CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_COMPILER gcc)

file(GLOB_RECURSE SOURCES src/*.cpp)

add_executable(hmi_bridge ${SOURCES})

target_include_directories(hmi_bridge PRIVATE 
    ${CMAKE_CURRENT_LIST_DIR}/../deps/ 
    ${CMAKE_CURRENT_LIST_DIR}/../deps/json/include
)