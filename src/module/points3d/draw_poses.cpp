#include <SurrealityCV/module/points3d/draw_poses.hpp>
#include <nlohmann/json.hpp>

scv::points3d::DrawPoses::DrawPoses(const std::string& json_config) {
    auto parsed_config = nlohmann::json::parse(json_config);
    float frame_length = 0.05;
    if (parsed_config.contains("length") && parsed_config["length"].is_number()) {
        frame_length = parsed_config["length"].get<float>();
    }
    int frame_thickness = 3;
    if (parsed_config.contains("thickness") && parsed_config["thickness"].is_number_integer()) {
        frame_thickness = parsed_config["thickness"].get<int>();
    }
    length_ = frame_length;
    thickness_ = frame_thickness;
}

scv::points3d::DrawPoses::DrawPoses(float length, int thickness) {
    length_ = length;
    thickness_ = thickness;
}

scv::points3d::DrawPoses::DrawPoses(float length) {
    length_ = length;
    thickness_ = 3;
}

scv::points3d::DrawPoses::DrawPoses() {
    length_ = 0.05;
    thickness_ = 3;
}

std::shared_ptr<scv::DataPacket> scv::points3d::DrawPoses::process(std::shared_ptr<scv::DataPacket> input) {
    auto poses3d = std::dynamic_pointer_cast<scv::Poses3D>(input);
    if (!poses3d) return nullptr;

    // Create the new frame
    std::shared_ptr<scv::Poses3D> new_frame = std::make_shared<scv::Poses3D>();
    new_frame->source_frame = std::move(poses3d->source_frame);
    
    // For each object with a pose
    // Assuming empty distortion
    cv::Mat distCoef;
    for (int i = 0; i < poses3d->labels.size(); i++) {
        cv::Vec3d rvec(poses3d->rotations[i].x, poses3d->rotations[i].y, poses3d->rotations[i].z);
        cv::Vec3d tvec(poses3d->translations[i].x, poses3d->translations[i].y, poses3d->translations[i].z);
        cv::drawFrameAxes(new_frame->source_frame->image, new_frame->source_frame->intrinsics, distCoef, rvec, tvec, length_, thickness_);
    }
    // Pass it on
    return new_frame;
}