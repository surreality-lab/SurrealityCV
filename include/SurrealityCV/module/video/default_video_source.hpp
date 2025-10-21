#pragma once

#include <SurrealityCV/module/common.hpp>
#include <SurrealityCV/module/video/opencv_video_source.hpp>
#include <SurrealityCV/module/video/visionos_main_camera_source.hpp>

#ifdef SUR_PLATFORM_VISIONOS
    using DefaultVideoSource = scv::video::VisionOSMainCameraSource;
#else
    using DefaultVideoSource = scv::video::OpenCVVideoSource;
#endif

REGISTER_MODULE(DefaultVideoSource);