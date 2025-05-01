cmake_minimum_required(VERSION 3.30)
project(SurrealityCV VERSION 1.0 LANGUAGES CXX)

add_library(SurrealityCV 
    ${CMAKE_SOURCE_DIR}/src/pipeline.cpp
    ${CMAKE_SOURCE_DIR}/src/module/common.cpp
    ${CMAKE_SOURCE_DIR}/src/module/video/opencv_video_source.cpp
    ${CMAKE_SOURCE_DIR}/src/module/video/frame_extractor.cpp
    ${CMAKE_SOURCE_DIR}/src/module/points2d/aruco_detector.cpp
    ${CMAKE_SOURCE_DIR}/src/module/points2d/draw_aruco_markers.cpp
    ${CMAKE_SOURCE_DIR}/src/module/sink/opencv_window_sink.cpp
)
target_include_directories(SurrealityCV PUBLIC "${CMAKE_SOURCE_DIR}/include")

find_package( OpenCV REQUIRED )
include_directories( ${OpenCV_INCLUDE_DIRS} )
target_link_libraries(SurrealityCV ${OpenCV_LIBS})

target_include_directories(SurrealityCV PUBLIC "${CMAKE_SOURCE_DIR}/3rdparty/json")

add_executable(SurrealityCVTests
    ${CMAKE_SOURCE_DIR}/tests/main.cpp
)
target_link_libraries(SurrealityCVTests SurrealityCV)
