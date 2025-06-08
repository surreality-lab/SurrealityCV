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
    auto start = scv::Module::create("OpenCVVideoSource", "{\"camera_index\": 1, \"intrinsics\": [2, 0, 0, 0, 2, 0, 0, 0, 2], \"extrinsics\": [1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16]}");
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
    auto start = scv::Module::create("OpenCVVideoSource", "{\"camera_index\": 1, \"intrinsics\": [[2, 0, 0], [0, 2, 0], [0, 0, 2]]}");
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

void basicCb(scv::Buffer* buf) {
    std::cout << "NEW BUFFER" << std::time(nullptr) << "!" << std::endl;
    std::vector<scv::BufferStream> streams = buf->getStreams();
    for (int i = 0; i < streams.size(); i++) {
        std::cout << "Stream " << i << ":" << std::endl;
        std::cout << "  Width: " << streams[i].getWidth() << std::endl;
        std::cout << "  Height: " << streams[i].getHeight() << std::endl;
        std::cout << "  Depth: " << streams[i].getDepth() << std::endl;
        std::cout << "  Data Address: " << std::hex << streams[i].getDataPtr() << std::dec << std::endl;
        std::cout << std::endl;
    }
    std::cout << std::endl;
    delete buf;
};

void cbTest() {
    auto start = scv::Module::create("OpenCVVideoSource", "{\"camera_index\": 1, \"intrinsics\": [[2, 0, 0], [0, 2, 0], [0, 0, 2]]}");
    auto aruco = scv::Module::create("ArucoDetector", "{\"dictionary_type\": 3}");
    auto drawer = scv::Module::create("DrawArucoMarkers", "");
    auto frame_exractor = scv::Module::create("FrameExtractorPoints2D", "");
    std::string cb_config = "{\"cb_ptr\": " + std::to_string(reinterpret_cast<unsigned long long>(&basicCb)) + "}";
    auto end = scv::Module::create("FrameBufferCallbackSink", cb_config);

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

int main(int argc, char const *argv[])
{
    cbTest();
    return 0;
}
