![logo.png](etc/logo.png)
# SurrealityCV

Originally by Griffin Hurt <[griffhurt@pitt.edu](mailto:griffhurt@pitt.edu)> and Calvin Brinkman with contributions from the rest of the [Surreality Lab](https://surreality.pitt.edu)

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
A more advanced example with a buffer callback in C would be:
```c
void callback(SCVBuffer buf) {
    int streams = scv_buffer_get_n_streams(buf);
    for (int i = 0; i < streams; i++) {
        int width = scv_buffer_get_stream_width(buf, i);
        int height = scv_buffer_get_stream_height(buf, i);
        int depth = scv_buffer_get_stream_depth(buf, i);
        void* data = scv_buffer_get_stream_data_ptr(buf, i);
        my_important_function(width, height, depth, data);
    }
}

int main() {
    SCVBufferCallback cb = callback;
    unsigned long long cb_addr = (unsigned long long)cb;
    char cb_config[128];
    sprintf(cb_config, "{\"cb_ptr\": %llu}", cb_addr);

    SCVHandle start = scv_create_module("OpenCVVideoSource", "");
    SCVHandle end = scv_create_module("FrameBufferCallbackSink", cb_config);
    SCVHandle pipeline = scv_create_pipeline();
    scv_add_module_to_pipeline(start, pipeline);
    scv_add_module_to_pipeline(end, pipeline);

    scv_pipeline_run_sync(pipeline);
    return 0;
}
```

A minimal Unity example:
```cs
void Start()
{
    float[] intrinsics = new float[] {
        1.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 1.0f
    };
    float[] extrinsics = new float[] {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };
    OpenCVVideoSource source = new OpenCVVideoSource(0, intrinsics, extrinsics);

    BufferCallbackSink.BufferCallback bufferCallback = (SurrealityCV.Buffer bf) =>
    {
        int streams = bf.GetNumStreams();
        Debug.Log("Got buffer!");
        Buffer.BufferStream stream0 = bf.GetStream(0);
        Debug.Log(stream0.GetWidth());
        Debug.Log(stream0.GetHeight());
        Debug.Log(stream0.GetDepth());
    };

    BufferCallbackSink sink = new FrameBufferCallbackSink(bufferCallback);

    pl = new Pipeline();
    pl.AddModule(source);
    pl.AddModule(sink);
    pl.Start();
}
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

## Implementing a New Module
To implement a new module in SurrealityCV, follow these steps:
1. Determine what category your module falls into:
    * `video` is for video sources that produce frames or image processing modules (ex: headset-specific camera, NDI video source, etc.)
    * `points2d` is for 2D object detection and tracking (ex: ArUco marker detection, Lucas–Kanade, etc.)
    * `points3d` is for 3D object solving and tracking (ex: Perspective-n-Point, DodecaPen, 4x4 tranformations, etc.)
    * `sink` is for outputting data from the pipeline. Currently, sinks produce `nullptr`, but in practice they should be passthrough (ex: OpenCV window, `BufferCallbackSink`, NDI output, etc.)
2. Create a header file in the proper folder under `include/SurrealityCV/module` with the name of your module
3. Create a class that extends `scv::Module` in the proper namespace
4. Create a JSON configuration constructor that takes type `const std::string& json_config` *Note: Unity's JSON serialization module only supports a subset of the standard. Please ensure it is compatible.*
5. Override `inputType()` and `outputType()` accordingly
6. Override `std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input)` with your main module logic
7. Add `REGISTER_MODULE(YourModuleName);` after your class definition
8. Add your header file as an include to `SurrealityCV/module/modules.hpp` so that it's seen by the C API
9. Add the module to `CMakeLists.txt`
10. Submit your Pull Request!

*See `debug_frame_sink.hpp` and/or `aruco_detector.hpp` as examples*

## TODO
- ✅ Create a callback sink module/figure out some way to get memory back to Unity (thinking right now that's going to be a `SCVBuffer` class so that lifetime
can be effectively managed)
- ✅ *(kinda, untested)* EZMarkerSolve Module (type Points3D)
- Automatically selected default source module like `DefaultSource` (would be `OpenCVVideoSource` on desktop and `VisionOSMainCameraSource` on VisionOS)
- MarkedObjectSolve (type Points3D)
- DodecaPen (hope you like `eigen` and Levenberg-Marquardt!)
- Fix my inconsistent typing (sometimes I like CamelCase, sometimes I like snake_case)
- ✅ Don't return instance `std::vector` objects by value, return them as a `const std::vector<T>&` because returning them by value may incur a copy (specifically in get modules functions)
- ✅ Convert sinks to be passthrough
- ✅ Unity plugin
- Add the rest of the created modules to the Unity code
- ✅ Determine whether it makes more sense for `BufferCallbackSink` to create a new thread to call the callback. Calling it synchronously might cause the main processing thread to block. 
- ✅ Make C# `SurrealityCV.Buffer` implement [`IDisposable`](https://learn.microsoft.com/en-us/dotnet/api/system.idisposable?view=net-9.0) so we don't end up with a billion buffers in flight.
- Make process() const if possible