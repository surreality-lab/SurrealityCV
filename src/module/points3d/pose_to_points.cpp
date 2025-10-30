#include <SurrealityCV/module/points3d/pose_to_points.hpp>


scv::points3d::PoseToPoints3D::PoseToPoints3D(const std::map<int, std::vector<cv::Point3f>>& labels_to_points) {
    for (const auto&[id, points] : labels_to_points) {
        // Convert the vector of points to a matrix for easy multiplication
        cv::Mat points_mat = cv::Mat(4,points.size(), CV_32F);
        for (int i = 0; i < points.size(); i++) {
            points_mat.at<float>(0, i) = points[i].x;
            points_mat.at<float>(1, i) = points[i].y;
            points_mat.at<float>(2, i) = points[i].z;
            // Prepare for homogenous transform
            points_mat.at<float>(3, i) = 1.0f;
        }

        // Add the entry to the map
        labels_to_points_[id] = points_mat;
    }
}

scv::points3d::PoseToPoints3D::PoseToPoints3D(const std::string &json_config) {
    auto parsed_config = nlohmann::json::parse(json_config);

    bool config_valid = true;
    if (parsed_config.contains("labels_to_points") && parsed_config["labels_to_points"].is_array()) {
        for (const auto& entry : parsed_config["labels_to_points"]) {
            // Make sure we have a label entry
            if (!entry.contains("label") || !entry["label"].is_number_integer()) {
                config_valid = false;
                break;
            }
            // Get the label for this pose
            auto label = entry["label"].get<int>();
            // Make sure we have a points array
            if (!entry.contains("points") || !entry["points"].is_array()) {
                config_valid = false;
                break;
            }

            // Create the Mat for this entry
            auto points_mat = cv::Mat(4, entry["points"].size(), CV_32F);

            // Get the points
            for (size_t i = 0; i < entry["points"].size(); i++) {
                auto& point = entry["point"][i];
                // Check point validity
                if (!point.contains("x") || !point["x"].is_number() ||
                    !point.contains("y") || !point["y"].is_number() ||
                    !point.contains("z") || !point["z"].is_number()) {
                    config_valid = false;
                    break;
                }
                // Add the point to the matrix
                points_mat.at<float>(0, i) = point["x"].get<float>();
                points_mat.at<float>(1, i) = point["y"].get<float>();
                points_mat.at<float>(2, i) = point["z"].get<float>();
                points_mat.at<float>(3, i) = 1.0f;
            }

            // Don't keep iterating if our config is already invalid
            if (!config_valid) {
                break;
            }

            labels_to_points_[label] = points_mat;
        }
    } else {
        config_valid = false;
    }

    // Config validity check
    if (!config_valid) {
        labels_to_points_.clear();
        throw std::runtime_error("Invalid JSON configuration for PoseToPoints3D.");
    }
}

std::shared_ptr<scv::DataPacket> scv::points3d::PoseToPoints3D::process(std::shared_ptr<DataPacket> input) {
    auto poses3d = std::dynamic_pointer_cast<scv::Poses3D>(input);
    if (!poses3d) return nullptr;

    auto pts3d = std::make_shared<scv::Points3D>();
    pts3d->source_frame = std::move(poses3d->source_frame);

    std::vector<int> new_labels;
    std::vector<std::vector<cv::Point3f>> new_points;
    new_labels.reserve(poses3d->labels.size());
    new_points.reserve(poses3d->labels.size());

    for (size_t i = 0; i < poses3d->labels.size(); i++) {
        const int label = poses3d->labels[i];

        auto it = labels_to_points_.find(label);
        if (it == labels_to_points_.end()) continue;
        const cv::Mat& points4xN = it->second;

        const cv::Point3f& tV = poses3d->translations[i];
        const cv::Vec3f& rV = poses3d->rotations[i];

        cv::Matx33f R;
        cv::Rodrigues(rV, R);

        cv::Matx44f T = cv::Matx44f::eye();
        T(0,0)=R(0,0); T(0,1)=R(0,1); T(0,2)=R(0,2);
        T(1,0)=R(1,0); T(1,1)=R(1,1); T(1,2)=R(1,2);
        T(2,0)=R(2,0); T(2,1)=R(2,1); T(2,2)=R(2,2);
        T(0,3)=tV.x;   T(1,3)=tV.y;   T(2,3)=tV.z;

        // Multiply the points
        const cv::Mat transformed = cv::Mat(T) * points4xN;

        // Extract them and put them in the vector
        std::vector<cv::Point3f> pts;
        pts.reserve(static_cast<size_t>(transformed.cols));
        for (size_t c = 0; c < transformed.cols; c++) {
            const float x = transformed.at<float>(0, c);
            const float y = transformed.at<float>(1, c);
            const float z = transformed.at<float>(2, c);
            // No homogenous divide necessary: all poses should be affine tfs
            pts.emplace_back(x, y, z);
        }

        new_labels.emplace_back(label);
        new_points.emplace_back(std::move(pts));
    }

    pts3d->labels = std::move(new_labels);
    pts3d->points = std::move(new_points);
    return pts3d;
}