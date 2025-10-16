#include <SurrealityCV/module/sink/buffer_callback_sink.hpp>
#include <SurrealityCV/module/common.hpp>
#include <SurrealityCV/pipeline.hpp>
#include <SurrealityCV/module/video/opencv_video_source.hpp>
#include <SurrealityCV/module/video/frame_extractor.hpp>
#include <SurrealityCV/module/sink/opencv_window_sink.hpp>
#include <SurrealityCV/module/sink/debug_frame_sink.hpp>
#include <SurrealityCV/module/points2d/aruco_detector.hpp>
#include <SurrealityCV/module/points2d/draw_aruco_markers.hpp>
#include <SurrealityCV/buffer.hpp>
#include <functional>
#include <iostream>
#include <memory>
#include <ostream>
#include <string>

void easyPipelineTest()
{
    auto start = std::make_shared<scv::video::OpenCVVideoSource>(0, cv::Mat::eye(cv::Size2i(3, 3), CV_32F), cv::Mat::eye(cv::Size2i(4, 4), CV_32F));
    auto end = std::make_shared<scv::sink::OpenCVWindowSink>();

    auto pipeline = scv::Pipeline();
    pipeline.add_module(start);
    pipeline.add_module(end);
    pipeline.run_sync();
}

void arucoPipelineTest()
{
    cv::Mat intr = cv::Mat::eye(3, 3, CV_32F);
    cv::Mat extr = cv::Mat::eye(4, 4, CV_32F);
    auto start = std::make_shared<scv::video::OpenCVVideoSource>(0, intr, extr);
    auto aruco = std::make_shared<scv::points2d::ArucoDetector>(cv::aruco::DICT_4X4_1000);
    auto drawer = std::make_shared<scv::points2d::DrawArucoMarkers>();
    auto frame_extractor = std::make_shared<scv::video::FrameExtractorPoints2D>();
    auto end = std::make_shared<scv::sink::OpenCVWindowSink>();

    auto pipeline = scv::Pipeline();
    pipeline.add_module(start);
    pipeline.add_module(aruco);
    pipeline.add_module(drawer);
    pipeline.add_module(frame_extractor);
    pipeline.add_module(end);
    pipeline.run_sync();
}

void arucoPipelineTest2()
{
    cv::Mat intr = cv::Mat::eye(3, 3, CV_32F);
    cv::Mat extr = cv::Mat::eye(4, 4, CV_32F);
    auto start = std::make_shared<scv::video::OpenCVVideoSource>(0, intr, extr);
    auto aruco = std::make_shared<scv::points2d::ArucoDetector>(cv::aruco::DICT_4X4_1000);
    auto drawer = std::make_shared<scv::points2d::DrawArucoMarkers>();
    auto frame_extractor = std::make_shared<scv::video::FrameExtractorPoints2D>();
    auto end = std::make_shared<scv::sink::OpenCVWindowSink>();

    auto pipeline = scv::Pipeline();
    pipeline.add_module(start);
    pipeline.add_module(aruco);
    pipeline.add_module(drawer);
    pipeline.add_module(frame_extractor);
    pipeline.add_module(end);
    pipeline.run_sync();
}


std::string vectorToString(const std::vector<std::string>& vec) {
    std::stringstream ss;
    std::for_each(vec.begin(), vec.end(), [&](std::string val){ ss << val << ", ";});
    return ss.str();
}

void moduleRegistrarTest() {
    auto start = scv::Module::create("OpenCVVideoSource", "{\"camera_index\": 0, \"intrinsics\": [2, 0, 0, 0, 2, 0, 0, 0, 2], \"extrinsics\": [1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16]}");
    auto aruco = scv::Module::create("ArucoDetector", "{\"dictionary_type\": 3}");
    auto drawer = scv::Module::create("DrawArucoMarkers", "");
    auto frame_exractor = scv::Module::create("FrameExtractorPoints2D", "");
    auto end = scv::Module::create("OpenCVWindowSink", "");

    std::cout << vectorToString(scv::Module::getAvailableModules()) << std::endl;

    auto pipeline = scv::Pipeline();
    pipeline.add_module(start);
    pipeline.add_module(aruco);
    pipeline.add_module(drawer);
    pipeline.add_module(frame_exractor);
    pipeline.add_module(end);
    pipeline.run_sync();
}

void asyncTest() {
    auto start = scv::Module::create("OpenCVVideoSource", "{\"camera_index\": 0, \"intrinsics\": [[2, 0, 0], [0, 2, 0], [0, 0, 2]]}");
    auto aruco = scv::Module::create("ArucoDetector", "{\"dictionary_type\": 3}");
    auto drawer = scv::Module::create("DrawArucoMarkers", "");
    auto frame_exractor = scv::Module::create("FrameExtractorPoints2D", "");
    auto end = scv::Module::create("DebugFrameSink", "");

    std::cout << vectorToString(scv::Module::getAvailableModules()) << std::endl;

    auto pipeline = scv::Pipeline();
    pipeline.add_module(start);
    pipeline.add_module(aruco);
    pipeline.add_module(drawer);
    pipeline.add_module(frame_exractor);
    pipeline.add_module(end);
    pipeline.async_start();
    std::cout << "Error? " << pipeline.async_error() << std::endl;
    std::cout << "Started? " << pipeline.async_is_running() << std::endl;
    pipeline.async_wait();
}

// void basicCb(scv::Buffer* buf) {
//     std::cout << "NEW BUFFER!" << std::endl;
//     std::vector<scv::BufferStream> streams = buf->getStreams();
//     const auto* data = static_cast<const float*>(streams[0].getDataPtr());
//     if (!streams.empty()) {
//         int nMarkers = streams[0].getHeight() / 4;
//         for (int i = 0; i < nMarkers; i++) {
//             int markerId = static_cast<int>(data[i * 3 * 4] / 4);
//             float corner1X = data[i * 3 * 4 + 1];
//             float corner1Y = data[i * 3 * 4 + 2];
//             float corner2X = data[i * 3 * 4 + 4];
//             float corner2Y = data[i * 3 * 4 + 5];
//             float corner3X = data[i * 3 * 4 + 7];
//             float corner3Y = data[i * 3 * 4 + 8];
//             float corner4X = data[i * 3 * 4 + 10];
//             float corner4Y = data[i * 3 * 4 + 11];
//             float avgX = (corner1X + corner2X + corner3X + corner4X) / 4;
//             float avgY = (corner1Y + corner2Y + corner3Y + corner4Y) / 4;
//             std::cout << "    Marker " << markerId << ": (" << avgX << ", " << avgY << ")" << std::endl;
//         }
//     }
//     std::cout << std::endl;
//     delete buf;
// };

void basicCb(scv::Buffer* buf) {
    std::cout << "NEW BUFFER!" << std::endl;
    std::vector<scv::BufferStream> streams = buf->getStreams();
    const auto* data = static_cast<const float*>(streams[0].getDataPtr());
    for (int i = 0; i < streams[0].getHeight(); i++) {
        int markerId = static_cast<int>(data[i * 7]);
        float markerX = data[i * 7 + 4];
        float markerY = data[i * 7 + 5];
        float markerZ = data[i * 7 + 6];
        std::cout << "    Marker " << markerId << ": " << markerX << ", " << markerY << ", " << markerZ << std::endl;
    }
}

void cbTest() {
    auto start = scv::Module::create("OpenCVVideoSource", "{\"camera_index\": 0, \"intrinsics\": [1.25924263e+03, 0.00000000e+00, 6.43332819e+02, 0.00000000e+00, 1.25916487e+03, 5.09877605e+02, 0.00000000e+00, 0.00000000e+00, 1.00000000e+00], \"dist_coeffs\": [-0.35904461, 0.08165685, -0.0005133,  0.00049468, 0.15824881]}");
    auto aruco = scv::Module::create("ArucoDetector", "{\"dictionary_type\": 3}");
    auto poser = scv::Module::create("EZMarkerSolve", "{\"marker_size\": 0.017}");
    std::string cb_config = "{\"cb_ptr\": " + std::to_string(reinterpret_cast<unsigned long long>(&basicCb)) + "}";
    auto end = scv::Module::create("Poses3DCallbackSink", cb_config);

    auto pipeline = scv::Pipeline();
    pipeline.add_module(start);
    pipeline.add_module(aruco);
    pipeline.add_module(poser);
    pipeline.add_module(end);
    pipeline.async_start();
    std::cout << "Error? " << pipeline.async_error() << std::endl;
    std::cout << "Started? " << pipeline.async_is_running() << std::endl;
    pipeline.async_wait();
    std::cout << "Error? " << pipeline.async_error() << std::endl;
    std::cout << "Started? " << pipeline.async_is_running() << std::endl;
}

void posesTest() {
    auto start = scv::Module::create("OpenCVVideoSource", "{\"camera_index\": 0, \"intrinsics\": [1.25924263e+03, 0.00000000e+00, 6.43332819e+02, 0.00000000e+00, 1.25916487e+03, 5.09877605e+02, 0.00000000e+00, 0.00000000e+00, 1.00000000e+00]}");
    auto aruco = scv::Module::create("ArucoDetector", "{\"dictionary_type\": 3}");
    auto poser = scv::Module::create("EZMarkerSolve", "{\"marker_size\": 0.017}");
    auto drawer = scv::Module::create("DrawPoses", "{\"length\": 0.0085}");
    auto extractor = scv::Module::create("FrameExtractorPoses3D", "");
    auto end = scv::Module::create("OpenCVWindowSink", "");

    auto pipeline = scv::Pipeline();
    pipeline.add_module(start);
    pipeline.add_module(aruco);
    pipeline.add_module(poser);
    pipeline.add_module(drawer);
    pipeline.add_module(extractor);
    pipeline.add_module(end);
    pipeline.run_sync();
}

int main(int argc, char const *argv[])
{
    // cbTest();
    posesTest();
    return 0;
}
