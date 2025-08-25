cmake_minimum_required(VERSION 3.30)
project(SurrealityCV VERSION 1.0 LANGUAGES C CXX)
enable_language(CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(CMAKE_EXPORT_COMPILE_COMMANDS True)

# Basic library configuration
add_library(${CMAKE_PROJECT_NAME} 
    ${CMAKE_SOURCE_DIR}/src/pipeline.cpp
    ${CMAKE_SOURCE_DIR}/src/buffer.cpp
    ${CMAKE_SOURCE_DIR}/src/module/common.cpp

    ${CMAKE_SOURCE_DIR}/src/module/video/opencv_video_source.cpp
    ${CMAKE_SOURCE_DIR}/src/module/video/visionos_main_camera_source.cpp
    ${CMAKE_SOURCE_DIR}/src/module/video/frame_extractor.cpp
    
    ${CMAKE_SOURCE_DIR}/src/module/points2d/aruco_detector.cpp
    ${CMAKE_SOURCE_DIR}/src/module/points2d/draw_aruco_markers.cpp
    
    ${CMAKE_SOURCE_DIR}/src/module/sink/opencv_window_sink.cpp
    ${CMAKE_SOURCE_DIR}/src/module/sink/debug_frame_sink.cpp
    ${CMAKE_SOURCE_DIR}/src/module/sink/buffer_callback_sink.cpp

    ${CMAKE_SOURCE_DIR}/src/module/points3d/ez_marker_solve.cpp
    ${CMAKE_SOURCE_DIR}/src/module/points3d/draw_poses.cpp
    
    ${CMAKE_SOURCE_DIR}/src/capi_singleton.cpp
    ${CMAKE_SOURCE_DIR}/src/scv_capi.cpp
    ${CMAKE_SOURCE_DIR}/include/SurrealityCV/scv_capi.h
)
target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC "${CMAKE_SOURCE_DIR}/include")

# JSON library (non-platform specific)
target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC "${CMAKE_SOURCE_DIR}/3rdparty/json")

# macOS build instructions
if (APPLE AND PLATFORM STREQUAL "DESKTOP")
    set(CMAKE_SYSTEM_NAME Darwin)
    # Linking/including OpenCV 
    find_package( OpenCV REQUIRED )
    include_directories( ${OpenCV_INCLUDE_DIRS} )
    target_link_libraries(${CMAKE_PROJECT_NAME} ${OpenCV_LIBS})

    target_compile_definitions(${CMAKE_PROJECT_NAME} PUBLIC
        SUR_PLATFORM_DESKTOP
    )
endif() 

# Windows build instructions
if (WIN32)
    
    # Linking/including OpenCV 
    find_package( OpenCV REQUIRED )
    include_directories( ${OpenCV_INCLUDE_DIRS} )
    target_link_libraries(${CMAKE_PROJECT_NAME} ${OpenCV_LIBS})

    target_compile_definitions(${CMAKE_PROJECT_NAME} PUBLIC
        SUR_PLATFORM_DESKTOP
    )
endif()

# visionOS build instructions
if (APPLE AND PLATFORM STREQUAL "VISIONOS")
    set(CMAKE_SYSTEM_NAME visionOS)
    set(CMAKE_OSX_SYSROOT "xros")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "2.0")
    set(CMAKE_OSX_ARCHITECTURES "arm64")

    # Add OpenCV
    add_library(OpenCV STATIC IMPORTED)
    set_property(TARGET OpenCV PROPERTY IMPORTED_LOCATION "${CMAKE_SOURCE_DIR}/3rdparty/opencv/xros/opencv2")
    target_include_directories(OpenCV INTERFACE
        "${CMAKE_SOURCE_DIR}/3rdparty/opencv/xros/headers"
    )
    target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OpenCV)

    # Add ARKit
    find_library(ARKit_LIB ARKit)
    if(ARKit_LIB)
        target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE ${ARKit_LIB})
    else()
        message(FATAL_ERROR "ARKit framework not found!")
    endif()

    # Add Foundation
    find_library(Foundation_LIB Foundation)
    if(Foundation_LIB)
        target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE ${Foundation_LIB})
    else()
        message(FATAL_ERROR "Foundation framework not found!")
    endif()

    # Add CoreVideo
    find_library(CoreVideo_LIB CoreVideo)
    if(CoreVideo_LIB)
        target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE ${CoreVideo_LIB})
    else()
        message(FATAL_ERROR "CoreVideo framework not found!")
    endif()

    # Set compile definitions
    target_compile_definitions(${CMAKE_PROJECT_NAME} PUBLIC
        SUR_PLATFORM_VISIONOS
    )

    set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES
        FRAMEWORK TRUE
        FRAMEWORK_VERSION A
        MACOSX_FRAMEWORK_IDENTIFIER edu.pitt.surreality.${CMAKE_PROJECT_NAME}
        MACOSX_FRAMEWORK_SHORT_VERSION_STRING ${PROJECT_VERSION}
        MACOSX_FRAMEWORK_BUNDLE_VERSION ${PROJECT_VERSION}
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "Apple Development"
        PUBLIC_HEADER "${CMAKE_SOURCE_DIR}/include/SurrealityCV/scv_capi.h"
    )
endif()

if (BUILD_DEMOS)
    add_executable(SurrealityCVDemos
        ${CMAKE_SOURCE_DIR}/demos/main.cpp
    )
    target_link_libraries(SurrealityCVDemos ${CMAKE_PROJECT_NAME})

    add_executable(SurrealityCVCDemos
        ${CMAKE_SOURCE_DIR}/demos/main_c.c
    )
    target_link_libraries(SurrealityCVCDemos ${CMAKE_PROJECT_NAME})
endif()