cmake_minimum_required(VERSION 3.15)
project(video_server)

set (CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_COMPILER gcc)

set(ENV{PKG_CONFIG_PATH} "C:\\Program Files\\gstreamer\\1.0\\msvc_x86_64\\lib\\pkgconfig\\")

find_package(PkgConfig)
pkg_check_modules(GST REQUIRED 
    gstreamer-1.0 
    gstreamer-webrtc-1.0 
    gstreamer-sdp-1.0)


file(GLOB_RECURSE SOURCES src/*.cpp)

add_executable(video_server ${SOURCES})
target_link_libraries(video_server ${GST_LIBRARIES})
target_include_directories(video_server PRIVATE ${GST_INCLUDE_DIRS})