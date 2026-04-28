cmake_minimum_required(VERSION 3.24)
project(SurrealityCV LANGUAGES C CXX VERSION 1.0.0)


set(CMAKE_CXX_STANDARD 20)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(SUR_PLATFORM "DESKTOP" CACHE STRING "Target platform")
set_property(CACHE SUR_PLATFORM PROPERTY STRINGS DESKTOP VISIONOS HOLOLENS QUEST)

# Set the correct library type
if (SUR_PLATFORM STREQUAL "VISIONOS")
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
else()
  set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
endif()

### DEPENDENCIES ###
# Figure out which OpenCV components we need
set(OPENCV_COMPONENTS core imgproc calib3d objdetect)
if (SUR_PLATFORM STREQUAL "DESKTOP")
  list(APPEND OPENCV_COMPONENTS highgui videoio)
endif()

find_package(OpenCV REQUIRED COMPONENTS ${OPENCV_COMPONENTS})

# nlohmann json
find_package(nlohmann_json 3.11 CONFIG QUIET)
if (NOT nlohmann_json_FOUND)
  include(FetchContent)
  FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3)
  FetchContent_MakeAvailable(nlohmann_json)
endif()

# Eigen3
find_package(Eigen3 3.3 CONFIG QUIET)
if (NOT Eigen3_FOUND)
  include(FetchContent)
  FetchContent_Declare(eigen
    GIT_REPOSITORY https://gitlab.com/libeigen/eigen.git
    GIT_TAG 3.4.0
  )
  FetchContent_MakeAvailable(eigen)  # defines Eigen3::Eigen (header-only)
endif()

### SOURCES ###

file(GLOB_RECURSE SOURCES "${CMAKE_SOURCE_DIR}/src/*.cpp")

add_library(SurrealityCV ${SOURCES})

target_include_directories(SurrealityCV
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(SurrealityCV
  PUBLIC
    ${OpenCV_LIBS}
    Eigen3::Eigen
    nlohmann_json::nlohmann_json
)

# Windows visibility rules
if (NOT WIN32)
  target_compile_options(SurrealityCV PRIVATE -fvisibility=hidden -fvisibility-inlines-hidden)
endif()

# Set to build
target_compile_definitions(SurrealityCV PRIVATE SURREALITYCV_BUILD)

### PER-PLATFORM PROPERTIES ###

if (SUR_PLATFORM STREQUAL "VISIONOS")
  # Set compile definition
  target_compile_definitions(SurrealityCV PRIVATE SUR_PLATFORM_VISIONOS)
  set_target_properties(SurrealityCV PROPERTIES
    OUTPUT_NAME "SurrealityCV"
    ARCHIVE_OUTPUT_NAME "SurrealityCV"
  )
elseif (SUR_PLATFORM STREQUAL "HOLOLENS")
  target_compile_definitions(SurrealityCV PRIVATE SUR_PLATFORM_HOLOLENS)
  target_compile_definitions(SurrealityCV PUBLIC WINAPI_FAMILY=WINAPI_FAMILY_APP)
  target_link_libraries(SurrealityCV PUBLIC WindowsApp)
  set_target_properties(SurrealityCV PROPERTIES
    OUTPUT_NAME "SurrealityCV"
    VS_WINDOWS_TARGET_PLATFORM_MIN_VERSION "10.0.17763.0"
  )
elseif (SUR_PLATFORM STREQUAL "QUEST")
  target_compile_definitions(SurrealityCV PRIVATE SUR_PLATFORM_QUEST)
  target_compile_definitions(SurrealityCV PRIVATE XR_USE_PLATFORM_ANDROID)

  # OpenXR headers only — the Khronos loader is supplied by Unity at runtime
  # and we resolve every entry point through xrGetInstanceProcAddr (handed in
  # from C# via the OpenXRFeature). This avoids fighting Unity's loader.
  find_package(OpenXR CONFIG QUIET)
  if (NOT OpenXR_FOUND)
    include(FetchContent)
    FetchContent_Declare(openxr_sdk
      GIT_REPOSITORY https://github.com/KhronosGroup/OpenXR-SDK.git
      GIT_TAG release-1.0.34
      GIT_SHALLOW TRUE)
    set(BUILD_LOADER OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(openxr_sdk)
  endif()
  target_link_libraries(SurrealityCV PUBLIC OpenXR::headers)

  target_link_libraries(SurrealityCV PUBLIC
    camera2ndk
    mediandk
    android
    log
  )

  set_target_properties(SurrealityCV PROPERTIES
    OUTPUT_NAME "SurrealityCV"
    BUILD_WITH_INSTALL_RPATH ON
    INSTALL_RPATH "\$ORIGIN")
else()
  target_compile_definitions(SurrealityCV PRIVATE SUR_PLATFORM_DESKTOP)
  set_target_properties(SurrealityCV PROPERTIES OUTPUT_NAME "SurrealityCV")

  # Add RPATHs for assistance
  if (APPLE)
    set_target_properties(SurrealityCV PROPERTIES
      MACOSX_RPATH ON
      BUILD_WITH_INSTALL_RPATH ON
      INSTALL_RPATH "@loader_path;@rpath")
  elseif (UNIX AND NOT APPLE)
    set_target_properties(SurrealityCV PROPERTIES
      BUILD_WITH_INSTALL_RPATH ON
      INSTALL_RPATH "\$ORIGIN:\$ORIGIN/..")
  endif()
endif()