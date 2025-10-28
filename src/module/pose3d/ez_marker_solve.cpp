#include <SurrealityCV/module/pose3d/ez_marker_solve.hpp>

scv::pose3d::EZMarkerSolve::EZMarkerSolve(const std::string& json_config)
: EZMarkerSolve([&]{
    try {
        const auto parsed = nlohmann::json::parse(json_config, /*cb*/nullptr, /*allow_exceptions*/true);
        if (parsed.contains("marker_size") && parsed["marker_size"].is_number()) {
            return parsed["marker_size"].get<float>();
        }
    } catch (...) { /* fall through to default */ }
    return 1.0f; // default meters
}()) {}

scv::pose3d::EZMarkerSolve::EZMarkerSolve(float marker_size)
: marker_size_(marker_size) {
    const float s = marker_size_ * 0.5f;
    marker_points_ = {
        {-s,  s, 0.f},
        { s,  s, 0.f},
        { s, -s, 0.f},
        {-s, -s, 0.f},
    };
}

std::shared_ptr<scv::DataPacket> scv::pose3d::EZMarkerSolve::process(std::shared_ptr<scv::DataPacket> input) {
    auto p2d = std::dynamic_pointer_cast<scv::Points2D>(input);
    if (!p2d) return nullptr;

    const auto& labels = p2d->labels;
    const auto& pts = p2d->points;

    if (labels.size() != pts.size() || (labels.size() % 4) != 0) {
        return nullptr;
    }

    const int nMarkers = static_cast<int>(labels.size() / 4);
    std::vector<int> markerIds;
    std::vector<std::vector<cv::Point2f>> markerCorners;
    markerIds.reserve(nMarkers);
    markerCorners.resize(nMarkers);

    for (int i = 0; i < nMarkers; i++) {
        auto& thisMarkerCorners = markerCorners[i];
        thisMarkerCorners.push_back(p2d->points[i * 4]);
        thisMarkerCorners.push_back(p2d->points[i * 4 + 1]);
        thisMarkerCorners.push_back(p2d->points[i * 4 + 2]);
        thisMarkerCorners.push_back(p2d->points[i * 4 + 3]);
    }

    // Camera intrinsics (solvePnP works better with doubles)
    cv::Mat Kd, Dd;
    p2d->source_frame->intrinsics.convertTo(Kd, CV_64F);
    // Convert extrinsics to double
    cv::Mat Extrinsics4x4d;
    p2d->source_frame->extrinsics.convertTo(Extrinsics4x4d, CV_64F);
    CV_Assert(Extrinsics4x4d.rows == 4 && Extrinsics4x4d.cols == 4);

    std::vector<cv::Point3f> outT;
    outT.reserve(nMarkers);
    std::vector<cv::Point3f> outR;
    outR.reserve(nMarkers);

    std::vector<cv::Point3d> objPts;
    objPts.reserve(marker_points_.size());
    for (auto& pt : marker_points_) {
        objPts.emplace_back(pt.x, pt.y, pt.z);
    }

    for (int i = 0; i < nMarkers; i++) {
        const auto& imgPoints = markerCorners[i];

        // Perform marker solve
        cv::Vec3d rvec, tvec;
        if (const bool res = cv::solvePnP(objPts, imgPoints, Kd, Dd, rvec, tvec, false, cv::SOLVEPNP_IPPE_SQUARE); !res) continue;

        // Construct the transformation for the marker in camera space
        cv::Matx33d Rcm;
        cv::Rodrigues(rvec, Rcm);
        cv::Matx44d Tcm = cv::Matx44d::eye();
        // This looks like garbage... too bad! - GH
        Tcm(0,0)=Rcm(0,0); Tcm(0,1)=Rcm(0,1); Tcm(0,2)=Rcm(0,2);
        Tcm(1,0)=Rcm(1,0); Tcm(1,1)=Rcm(1,1); Tcm(1,2)=Rcm(1,2);
        Tcm(2,0)=Rcm(2,0); Tcm(2,1)=Rcm(2,1); Tcm(2,2)=Rcm(2,2);
        Tcm(0,3)=tvec[0];
        Tcm(1,3)=tvec[1];
        Tcm(2,3)=tvec[2];

        // Extract the extrinsics into a Mtx44d
        cv::Matx44d Twc;
        Extrinsics4x4d.copyTo(Twc);

        // Finally we can do the multiplication to be in camera space
        cv::Matx44d Twm = Twc * Tcm;

        if (p2d->source_frame->coordinate_convention == CoordinateConvention::RIGHT_HANDED) {
            // Perform a Z flip (pre and post multiply diag(1, 1, -1, 1))
            Twm(0, 2) *= -1;
            Twm(1, 2) *= -1;
            Twm(2, 0) *= -1;
            Twm(2, 1) *= -1;
            Twm(2, 3) *= -1;
        }

        // Perform the Y rotation (aka post multiply diag(-1, 1, -1, 1)
        Twm(0, 0) *= -1;
        Twm(1, 0) *= -1;
        Twm(2, 0) *= -1;
        Twm(0, 2) *= -1;
        Twm(1, 2) *= -1;
        Twm(2, 2) *= -1;

        // Extract the rotation and position from the tf
        cv::Matx33d Rwm(Twm(0,0),Twm(0,1),Twm(0,2),
                        Twm(1,0),Twm(1,1),Twm(1,2),
                        Twm(2,0),Twm(2,1),Twm(2,2));
        cv::Vec3d tWM(Twm(0,3),Twm(1,3),Twm(2,3));

        // Convert rotation back to rodrigues
        cv::Vec3d rWM;
        cv::Rodrigues(Rwm, rWM);

        // Store it as a float
        outT.emplace_back(static_cast<float>(tWM[0]), static_cast<float>(tWM[1]), static_cast<float>(tWM[2]));
        outR.emplace_back(static_cast<float>(rWM[0]), static_cast<float>(rWM[1]), static_cast<float>(rWM[2]));
        markerIds.emplace_back(p2d->labels[i * 4] / 4);
    }

    auto result = std::make_shared<Poses3D>();
    result->translations = std::move(outT);
    result->rotations = std::move(outR);
    result->labels = std::move(markerIds);
    result->source_frame = std::move(p2d->source_frame);
    return result;
}