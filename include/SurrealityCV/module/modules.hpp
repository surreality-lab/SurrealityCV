#include <SurrealityCV/module/common.hpp>

// Points 2D

#include <SurrealityCV/module/points2d/aruco_detector.hpp>
#include <SurrealityCV/module/points2d/draw_aruco_markers.hpp>

// Sink

#include <SurrealityCV/module/sink/buffer_callback_sink.hpp>
#include <SurrealityCV/module/sink/debug_frame_sink.hpp>
#include <SurrealityCV/module/sink/opencv_window_sink.hpp>

// Video

#include <SurrealityCV/module/video/opencv_video_source.hpp>
#include <SurrealityCV/module/video/frame_extractor.hpp>
#include <SurrealityCV/module/video/visionos_main_camera_source.hpp>
#include <SurrealityCV/module/video/hololens_video_source.hpp>
#include <SurrealityCV/module/video/quest_video_source.hpp>

// Pose 3D

#include <SurrealityCV/module/pose3d/ez_marker_solve.hpp>
#include <SurrealityCV/module/pose3d/draw_poses.hpp>
#include <SurrealityCV/module/pose3d/marked_object_solve.hpp>

// Points 3D

#include <SurrealityCV/module/points3d/pose_to_points.hpp>