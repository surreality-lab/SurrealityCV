![logo.png](etc/logo.png)
# SurrealityCV

Originally by Griffin Hurt <[griffhurt@pitt.edu](mailto:griffhurt@pitt.edu)> and Calvin Brinkman <[cbrinkman@pitt.edu](mailto:cbrinkman@pitt.edu)> with contributions from the rest of the [Surreality Lab](https://surreality.pitt.edu)

 ***[SurrealityCV was recently presented at SUI 2025!](https://dl.acm.org/doi/abs/10.1145/3694907.3765953)***

## What is SurrealityCV?
SurrealityCV is an **extensible, multiplatform** native plugin for Unity that provides computer vision functionality. The primary focus of the plugin is for **fiducial marker tracking**, **registration**, and **low-latency streaming**.

## Installing SurrealityCV

The easiest way to install SurrealityCV is to download the most recent .zip file from [Releases](https://github.com/surreality-lab/SurrealityCV/releases), open the Unity Package Manager, click the "+" button in the top left corner, click "Install package from disk...", and select the `package.json` file. You can also copy the folder into the `Packages` directory in your Unity project.

## SurrealityCV Usage
To use the plugin, you create a **pipeline** which consists of several **modules**. Each module takes some type of input (which may be none) and produces an output (which may also be none). Image data will begin at a **source** module (usually a camera or streaming source) and end at a **sink** module (usually an interop buffer that Unity can access). The simplest pipeline would be a sink attached to a source, for instance:
```cs
private Pipeline _pl;

void Start()
{
    DefaultVideoSource source = new DefaultVideoSource();
    FrameBufferCallbackSink sink = new FrameBufferCallbackSink(buffer => {
        int streams = bf.GetNumStreams();
        Debug.Log("Got buffer!");
        Buffer.BufferStream stream0 = bf.GetStream(0);
        Debug.Log(stream0.GetWidth());
        Debug.Log(stream0.GetHeight());
        Debug.Log(stream0.GetDepth());
    });

    pl = new Pipeline();
    pl.AddModule(source);
    pl.AddModule(sink);
    pl.Start();
}
```

## Building SurrealityCV
The easiest method to build SurrealityCV is by using the build script. The build script will automatically build OpenCV for your target (or use the system version, if available) and install all necessary binaries into the Unity package under `Plugins`:
```bash
python tools/build.py [--debug] {desktop,visionos}
```
CMake presets are also available once OpenCV is built or installed for the target platform.

*Note: The HoloLens version of SurrealityCV is still in development as of November 2025. While the frame provider does compile for WSL on ARM Windows, we currently lack the hardware required to build the corresponding Unity wrapper. Any support from the community on this would be greatly appreciated!*

### Building Documentation
You can build documentation for SurrealityCV automatically with Doxygen:
```bash
doxygen Doxyfile
```


## Current Modules
* `SurrealityCV.Module.Points2D`
    * `ArucoDetector`: Detects ArUco markers and returns the 2D position of their corners in image space
    * `DrawArucoMarkers`: Draws detected ArUco markers on a frame in 2D
* `SurrealityCV.Module.Points3D`
    * `PoseToPoints3D`: Transforms a series of points by a transformation matrix or pose from a previous step
* `SurrealityCV.Module.Pose3D`
    * `DrawPoses`: Draws a set of poses onto the frame for visualization or debugging.
    * `EZMarkerSolve`: Solves for the pose of ArUco markers using `IPPE_SQUARE`. Assumes all markers have the same size (useful for tracking multiple objects of the same general form).
    * `MarkedObjectSolve`: Solves for the pose of an object with fiducial markers on it. Solve method is configurable.
* `SurrealityCV.Module.Sink`
    * `BufferCallbackSink` and its variants: Used to transfer data back to Unity by calling a function whenever a frame completes.
    * `DebugFrameSink`: Prints some helpful information to the terminal about the status of the last frame.
    * `OpenCVWindowSink`: Outputs frames to a window with OpenCV. Only works from the main thread, so not very helpful outside of C++.
* `SurrealityCV.Module.Video`
    * `DefaultVideoSource`: Automatically picks the ideal video source for your platform.
    * `FrameExtractor`: Extracts the original frame from the output of a module of a different type.
    * `HoloLens2VideoSource`: *Currently broken.* We are in the process of repairing it!
    * `OpenCVVideoSource`: Uses OpenCV to open the user's webcam.
    * `VisionOSMainCameraSource`: Opens the main camera on the Apple Vision Pro. Requires an [`Enterprise.license`](https://developer.apple.com/documentation/visionOS/building-spatial-experiences-for-business-apps-with-enterprise-apis) file from Apple.


## Implementing a New Module
To implement a new module in SurrealityCV, follow these steps:
1. Determine what category your module falls into:
    * `video` is for video sources that produce frames or image processing modules (ex: headset-specific camera, NDI video source, etc.)
    * `points2d` is for 2D object detection and tracking (ex: ArUco marker detection, Lucas–Kanade, etc.)
    * `pose3d` is for 3D object solving and tracking (ex: Perspective-n-Point, DodecaPen, 4x4 tranformations, etc.)
    * `points3d` is for 3D point data (point clouds, debugging that markers are being detected at the right size, etc.)
    * `sink` is for outputting data from the pipeline (ex: OpenCV window, `BufferCallbackSink`, NDI output, etc.).
2. Create a header file in the proper folder under `include/SurrealityCV/module` with the name of your module
3. Create a class that extends `scv::Module` in the proper namespace
4. Create a JSON configuration constructor that takes type `const std::string& json_config` *Note: Unity's JSON serialization module only supports a subset of the standard. Please ensure it is compatible.*
5. Override `inputType()` and `outputType()` accordingly
6. Override `std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input)` with your main module logic
7. Add `REGISTER_MODULE(YourModuleName);` after your class definition
8. Add your header file as an include to `include/SurrealityCV/module/modules.hpp` so that it's seen by the C API
9. Create your C# wrapper in the `unity/edu.pitt.surreality.surrealitycv/Runtime/SurrealityCV/Module` folder under the proper subdirectory.
10. Submit your pull request!

*See `debug_frame_sink.hpp` and/or `aruco_detector.hpp` as examples*


## Citing SurrealityCV
If you find our application useful, please cite [our paper](https://doi.org/10.1145/3694907.3765953):
```bibtex
@inproceedings{10.1145/3694907.3765953,
  author = {Hurt, Griffin J and Brinkman, Calvin and Crosby, Ethan and Dhamale, Akshat and Andrews, Edward and Biehl, Jacob},
  title = {SurrealityCV: An Open-Source, Cross-Platform Unity Library for Mixed Reality Computer Vision},
  year = {2025},
  isbn = {9798400712593},
  publisher = {Association for Computing Machinery},
  address = {New York, NY, USA},
  url = {https://doi.org/10.1145/3694907.3765953},
  doi = {10.1145/3694907.3765953},
  booktitle = {Proceedings of the 2025 ACM Symposium on Spatial User Interaction},
  articleno = {43},
  numpages = {3},
  keywords = {Mixed Reality, Augmented Reality, Computer Vision, Unity, Rapid Prototyping},
  location = {
  },
  series = {SUI '25},
}
```