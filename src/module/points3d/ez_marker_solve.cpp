#include "SurrealityCV/datapacket.hpp"
#include <SurrealityCV/module/points3d/ez_marker_solve.hpp>
#include <opencv2/calib3d.hpp>
#include <nlohmann/json.hpp>
#include <vector>

scv::points3d::EZMarkerSolve::EZMarkerSolve(const std::string& json_config) {
    auto parsed_config = nlohmann::json::parse(json_config);
    if (parsed_config.contains("marker_size") && parsed_config["marker_size"].is_number()) {
        EZMarkerSolve(parsed_config["marker_size"].get<float>());
    } else {
        // Assume size 1.0
        EZMarkerSolve(1.0);
    }
}

scv::points3d::EZMarkerSolve::EZMarkerSolve(float marker_size) : marker_size_(marker_size) {
    marker_points_ = {
        {-marker_size_ / 2, marker_size_ / 2, 0},
        {marker_size_ / 2, marker_size_ / 2, 0},
        {marker_size_ / 2, -marker_size_ / 2, 0},
        {-marker_size_ / 2, -marker_size_ / 2, 0},
    };
}

std::shared_ptr<scv::DataPacket> scv::points3d::EZMarkerSolve::process(std::shared_ptr<scv::DataPacket> input) {
    auto p2d = std::dynamic_pointer_cast<scv::Points2D>(input);
    if (!p2d) return nullptr;

    // Reshape input
    std::vector<int> markerIds;
    std::vector<std::vector<cv::Point2f>> markerCorners;
    markerIds.reserve(p2d->labels.size() / 4);
    markerCorners.reserve(p2d->labels.size() / 4);
    for (int i = 0; i < p2d->labels.size(); i += 4) {
        markerIds.push_back(p2d->labels[i] / 4);
        markerCorners.push_back(std::vector<cv::Point2f>());
        markerCorners[i / 4].push_back(p2d->points[i]);
        markerCorners[i / 4].push_back(p2d->points[i + 1]);
        markerCorners[i / 4].push_back(p2d->points[i + 2]);
        markerCorners[i / 4].push_back(p2d->points[i + 3]);
    }
    if (markerIds.size() != markerCorners.size()) {
        return nullptr;
    }

    // Get camera intrinsics/extrinsics
    cv::Mat intrinsics = p2d->source_frame->intrinsics;
    cv::Mat extrinsics = p2d->source_frame->extrinsics;

    // Vector for output points and labels
    std::vector<cv::Point3f> output_translations;
    std::vector<cv::Point3f> output_rotations;
    std::vector<int> labels;
    output_translations.reserve(markerIds.size());
    output_rotations.reserve(markerIds.size());
    labels.reserve(markerIds.size());

    for (int i = 0; i < markerIds.size(); i++) {
        cv::Mat rvec;
        cv::Mat tvec;
        bool ret = cv::solvePnP(marker_points_, markerCorners[i], intrinsics, cv::Mat(), rvec, tvec, false, cv::SOLVEPNP_IPPE_SQUARE);
        if (!ret) {
            continue;
        }
        // Convert rotation vector to a matrix
        cv::Mat rmat;
        cv::Rodrigues(rvec, rmat);
        // Create the tranformation matrix (crying in data operations)
        cv::Mat tform = cv::Mat(4, 4, CV_32F);
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 3; col++) {
                tform.at<float>(row, col) = rmat.at<float>(row, col);
            }
            tform.at<float>(i, 3) = tvec.at<float>(i);
        }
        // Tranform by extrinsics
        cv::Mat finalTform = extrinsics * tform;
        // Do it in reverse!
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 3; col++) {
                rmat.at<float>(row, col) = finalTform.at<float>(row, col);
            }
            tvec.at<float>(i) = finalTform.at<float>(i, 3);
        }
        cv::Rodrigues(rmat, rvec);
        // Finally copy into the std::vector
        cv::Point3f trans;
        trans.x = tvec.at<float>(0);
        trans.y = tvec.at<float>(1);
        trans.y = tvec.at<float>(2);
        cv::Point3f rot;
        rot.x = rvec.at<float>(0);
        rot.y = rvec.at<float>(1);
        rot.y = rvec.at<float>(2);
        output_translations.push_back(trans);
        output_rotations.push_back(rot);
        labels.push_back(markerIds[i]);
    }

    // Craft the points 3d
    std::shared_ptr<scv::Poses3D> toReturn = std::make_shared<scv::Poses3D>();
    toReturn->translations = std::move(output_translations);
    toReturn->rotations = std::move(output_rotations);
    toReturn->labels = std::move(labels);
    toReturn->source_frame = std::move(p2d->source_frame);
    
    // Return it!
    return toReturn;
}