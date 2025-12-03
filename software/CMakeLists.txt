cmake_minimum_required(VERSION 3.15)
project(condor)

set (CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_COMPILER gcc)

SET("OpenCV_DIR" "C:/Users/antoi/Documents/code/opencv/build/install/x64/vc17/lib")
find_package(OpenCV REQUIRED)
link_directories(
    "C:/Users/antoi/Documents/code/opencv/build/lib/Debug"
    "C:/Users/antoi/Documents/code/opencv/build/install/x64/vc17/lib/")


file(GLOB_RECURSE SOURCES src/*.cpp)
add_executable(condor ${SOURCES})
target_include_directories(condor PRIVATE include deps/OneOf/include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(condor 
    "opencv_core4130d.lib"
    "opencv_imgproc4130d.lib"
    "opencv_highgui4130d.lib"
    "opencv_core4130.lib"
    "opencv_imgproc4130.lib"
    "opencv_highgui4130.lib"
    XInput)