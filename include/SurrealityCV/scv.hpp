#pragma once

#include <SurrealityCV/pipeline.hpp>
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/buffer.hpp>
#include <SurrealityCV/capi_singleton.hpp>

#include <SurrealityCV/module/common.hpp>

#include <SurrealityCV/module/video/opencv_video_source.hpp>
#include <SurrealityCV/module/video/frame_extractor.hpp>
#include <SurrealityCV/module/video/visionos_main_camera_source.hpp>

#include <SurrealityCV/module/points2d/aruco_detector.hpp>
#include <SurrealityCV/module/points2d/draw_aruco_markers.hpp>

#include <SurrealityCV/module/sink/debug_frame_sink.hpp>
#include <SurrealityCV/module/sink/opencv_window_sink.hpp>
#include <SurrealityCV/module/sink/buffer_callback_sink.hpp>