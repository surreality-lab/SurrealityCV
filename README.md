![logo.png](etc/logo.png)
# SurrealityCV

Originally by Griffin Hurt <[griffhurt@pitt.edu](mailto:griffhurt@pitt.edu)> with contributions from the rest of the [Surreality Lab](https://surreality.pitt.edu)

## What is SurrealityCV?
SurrealityCV is an **extensible, multiplatform** native plugin for Unity that provides computer vision functionality. The primary focus of the plugin is for **fiducial marker tracking**, **registration**, and **low-latency streaming**.

## SurrealityCV Usage
To use the plugin, you create a **pipeline** which consists of several **modules**. Each module takes some type of input (which may be none) and produces an output (which may also be none). Image data will begin at a **source** module (usually a camera or streaming source) and end at a **sink** module (usually an interop buffer that Unity can access). The simplest pipeline would be a sink attached to a source, for instance (in C++):
```c++
auto start = std::make_shared<scv::video::OpenCVVideoSource>(0, cv::Mat::eye(cv::Size2i(3, 3), CV_32F), cv::Mat::eye(cv::Size2i(4, 4), CV_32F));
auto end = std::make_shared<scv::sink::OpenCVWindowSink>();

auto pipeline = scv::Pipeline();
pipeline.add_module(start);
pipeline.add_module(end);
pipeline.run_sync();
```

## Building SurrealityCV
The SurrealityCV project is built with CMake with presets for major platforms. To build for Desktop:
```bash
cmake --preset desktop
cmake --build ./build/desktop
```
To build for visionOS:
```bash
cmake --preset visionOS
cmake --build ./build/visionOS
```

## TODO
- Create a callback sink module/figure out some way to get memory back to Unity (thinking right now that's going to be a `SCVBuffer` class so that lifetime
can be effectively managed)
- EZMarkerSolve Module (type Points3D)
- Automatically selected default source module like `DefaultSource` (would be `OpenCVVideoSource` on desktop and `VisionOSMainCameraSource` on VisionOS)
- MarkedObjectSolve (type Points3D)
- DodecaPen (hope you like `eigen` and Levenberg-Marquardt!)
- Fix my inconsistent typing (sometimes I like CamelCase, sometimes I like snake_case)
- Don't return instance `std::vector` objects by value, return them as a `const std::vector<T>&` because returning them by value may incur a copy (likewise, add a `numModules()` function to `Module` class)