#include <SurrealityCV/module/sink/debug_frame_sink.hpp>

#include <iostream>
#include <ostream>

std::shared_ptr<scv::DataPacket> scv::sink::DebugFrameSink::process(std::shared_ptr<scv::DataPacket> input) {
    auto frame = std::dynamic_pointer_cast<scv::Frame>(input);
    if (!frame) return nullptr;
    
    std::cout << "Frame Information:" << std::endl;
    std::cout << "  Size: " << frame->image.cols << "x" << frame->image.rows << std::endl;
    std::cout << "  Empty?: " << (frame->image.empty() ? "Yes" : "No") << std::endl;
    std::cout << "  Intrinsics: [" << std::endl;
    for (int i = 0; i < 3; i++) {
        std::cout << "    " << frame->intrinsics.at<float>(i, 0) << ", " << frame->intrinsics.at<float>(i, 1) << ", " << frame->intrinsics.at<float>(i, 2) << std::endl;
    }
    std::cout << "  ]" << std::endl;
    std::cout << "  Extrinsics: [" << std::endl;
    for (int i = 0; i < 4; i++) {
        std::cout << "    " << frame->extrinsics.at<float>(i, 0) << ", " << frame->extrinsics.at<float>(i, 1) << ", " << frame->extrinsics.at<float>(i, 2) << ", " << frame->extrinsics.at<float>(i, 3) << std::endl;
    }
    std::cout << "  ]" << std::endl;
    std::cout << "Timestamp: " << frame->timestamp << std::endl;
    std::cout << std::endl;

    return std::move(frame);
}