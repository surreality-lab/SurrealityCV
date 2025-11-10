#include <SurrealityCV/module/pose3d/marked_object_solve.hpp>

scv::pose3d::MarkedObjectSolve::MarkedObjectSolve(const std::string& json_config) {
    auto parsed = nlohmann::json::parse(json_config);

    // Ensure we have an objects array
    if (parsed.contains("objects") && parsed["objects"].is_array()) {
        // Loop through the objects
        int object_id = 0;
        for (auto& object : parsed["objects"]) {
            // Skip invalid objects
            if (!object.is_object()) {
                object_id++;
                continue;
            }
            if (!object.contains("marker_ids") || !object.contains("points")) {
                object_id++;
                continue;
            }
            if (!object["marker_ids"].is_array() || !object["points"].is_array()) {
                object_id++;
                continue;
            }
            if (object["points"].size() != object["marker_ids"].size() * 4) {
                object_id++;
                continue;
            }
            // Loop through ids
            for (int i = 0; i < object["marker_ids"].size(); ++i) {
                auto& marker_id = object["marker_ids"].at(i);
                if (!marker_id.is_number_integer()) {
                    continue;
                }
                std::vector<cv::Point3f> marker_pts;
                marker_pts.reserve(4);
                bool obj_valid = true;
                for (int j = 0; j < 4; j++) {
                    auto& this_pt = object["points"].at(4 * i + j);
                    // Check point validity
                    if (!this_pt.is_object()) {
                        obj_valid = false;
                        break;
                    }
                    if (!this_pt.contains("x") || !this_pt.contains("y") || !this_pt.contains("z")) {
                        obj_valid = false;
                        break;
                    }
                    if (!this_pt["x"].is_number() || !this_pt["y"].is_number() || !this_pt["z"].is_number()) {
                        obj_valid = false;
                        break;
                    }
                    marker_pts.emplace_back<cv::Point3f>({
                        this_pt["x"].get<float>(),
                        this_pt["y"].get<float>(),
                        this_pt["z"].get<float>()
                    });
                }
                if (!obj_valid) {
                    continue;
                }
                marker_ids_to_corner_positions_[marker_id.get<int>()] = std::move(marker_pts);
                marker_ids_to_object_ids_[marker_id.get<int>()] = object_id;
            }
            object_id++;
        }
    }

    if (parsed.contains("method") && parsed["method"].is_string()) {
        if (parsed["method"] == "iterative") {
            method_ = cv::SOLVEPNP_ITERATIVE;
        } else if (parsed["method"] == "epnp") {
            method_ = cv::SOLVEPNP_EPNP;
        } else {
            method_ = cv::SOLVEPNP_ITERATIVE;
        }
    } else {
        method_ = cv::SOLVEPNP_ITERATIVE;
    }
}

scv::pose3d::MarkedObjectSolve::MarkedObjectSolve(const std::vector<std::tuple<std::vector<int>, std::vector<cv::Point3f>>>& objects, cv::SolvePnPMethod method) {
    int i = 0;
    for (const auto& obj : objects) {
        const auto& markers = std::get<0>(obj);
        const auto& points = std::get<1>(obj);

        // Skip invalid entries
        if (points.size() != markers.size() * 4) {
            i++;
            continue;
        }
        for (int j = 0; j < markers.size(); j++) {
            // Make sure this marker doesn't belong to another object
            if (auto mto_it = marker_ids_to_object_ids_.find(markers[j]); mto_it != marker_ids_to_object_ids_.end()) {
                continue;
            }
            // Assign this marker ID to this object
            marker_ids_to_object_ids_[markers[j]] = i;
            // Add the four corners
            marker_ids_to_corner_positions_[markers[j]] = {
                points[4*j + 0],
                points[4*j + 1],
                points[4*j + 2],
                points[4*j + 3]
            };
        }
        // Next object ID
        i++;
    }
    method_ = method;
}

std::shared_ptr<scv::DataPacket> scv::pose3d::MarkedObjectSolve::process(std::shared_ptr<scv::DataPacket> input) {
    auto p2d = std::dynamic_pointer_cast<scv::Points2D>(input);
    if (!p2d) return nullptr;

    const auto& labels = p2d->labels;
    const auto& pts2d  = p2d->points;

    if (labels.size() != pts2d.size() || (labels.size() % 4) != 0) {
        return nullptr;
    }

    const int nMarkers = static_cast<int>(labels.size() / 4);
    std::vector<int> markerIds;
    std::vector<std::vector<cv::Point2f>> markerCorners;
    markerIds.reserve(nMarkers);
    markerCorners.resize(nMarkers);

    for (int i = 0; i < nMarkers; i++) {
        auto& thisMarkerCorners = markerCorners[i];
        thisMarkerCorners.push_back(pts2d[i * 4]);
        thisMarkerCorners.push_back(pts2d[i * 4 + 1]);
        thisMarkerCorners.push_back(pts2d[i * 4 + 2]);
        thisMarkerCorners.push_back(pts2d[i * 4 + 3]);
        markerIds.push_back(labels[i*4]);
    }

    // Camera intrinsics (solvePnP works better with doubles)
    cv::Mat Kd, Dd;
    p2d->source_frame->intrinsics.convertTo(Kd, CV_64F);
    // Convert extrinsics to double
    cv::Mat Extrinsics4x4d;
    p2d->source_frame->extrinsics.convertTo(Extrinsics4x4d, CV_64F);
    CV_Assert(Extrinsics4x4d.rows == 4 && Extrinsics4x4d.cols == 4);

    std::map<int, std::vector<cv::Point3f>> object_points_by_id;
    std::map<int, std::vector<cv::Point2f>> image_points_by_id;

    for (size_t i = 0; i < markerIds.size(); i++) {
        // Try to find this marker's associated object
        auto it_mto = marker_ids_to_object_ids_.find(markerIds[i]);
        if (it_mto == marker_ids_to_object_ids_.end()) continue;
        const int& object_id = it_mto->second;
        // Make sure this marker has a 3D position
        auto it_mtp = marker_ids_to_corner_positions_.find(markerIds[i]);
        if (it_mtp == marker_ids_to_corner_positions_.end()) continue;
        const std::vector<cv::Point3f>& marker_corner_positions = it_mtp->second;

        // Add point correspondences for this object
        object_points_by_id[object_id].push_back(marker_corner_positions[0]);
        object_points_by_id[object_id].push_back(marker_corner_positions[1]);
        object_points_by_id[object_id].push_back(marker_corner_positions[2]);
        object_points_by_id[object_id].push_back(marker_corner_positions[3]);

        image_points_by_id[object_id].push_back(markerCorners[i][0]);
        image_points_by_id[object_id].push_back(markerCorners[i][1]);
        image_points_by_id[object_id].push_back(markerCorners[i][2]);
        image_points_by_id[object_id].push_back(markerCorners[i][3]);
    }

    std::vector<cv::Point3f> outT;
    outT.reserve(object_points_by_id.size());
    std::vector<cv::Point3f> outR;
    outR.reserve(object_points_by_id.size());
    std::vector<int> objectIds;
    objectIds.reserve(object_points_by_id.size());

    // For each of the objects, solvePnP
    for (const auto& object_points_pair : object_points_by_id) {
        const int& object_id = object_points_pair.first;
        // Get the object points for this object
        const std::vector<cv::Point3f>& object_points = object_points_pair.second;
        // Ensure we have image points for this object
        auto it_image_pts = image_points_by_id.find(object_id);
        if (it_image_pts == image_points_by_id.end()) continue;
        const std::vector<cv::Point2f>& image_points = it_image_pts->second;
        // Check if this object has a prior guess
        bool usePoseGuess = false;
        cv::Vec3d rvec;
        cv::Vec3d tvec;
        if (method_ == cv::SOLVEPNP_ITERATIVE) {
            auto it_last_pose = object_last_poses_.find(object_id);
            if (it_last_pose != object_last_poses_.end()) {
                // Grab the last available position for the object
                tvec = std::get<0>(it_last_pose->second);
                rvec = std::get<1>(it_last_pose->second);
                usePoseGuess = true;
            }
        }
        // Peform the solve
        if (const bool res = cv::solvePnP(object_points, image_points, Kd, Dd, rvec, tvec, usePoseGuess, method_); !res) continue;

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

        // Extract the rotation and position from the tf
        cv::Matx33d Rwm(Twm(0,0),Twm(0,1),Twm(0,2),
                        Twm(1,0),Twm(1,1),Twm(1,2),
                        Twm(2,0),Twm(2,1),Twm(2,2));
        cv::Vec3d tWM(Twm(0,3),Twm(1,3),Twm(2,3));

        // Convert rotation back to rodrigues
        cv::Vec3d rWM;
        cv::Rodrigues(Rwm, rWM);

        // Store as a float
        outT.emplace_back(static_cast<float>(tWM[0]), static_cast<float>(tWM[1]), static_cast<float>(tWM[2]));
        outR.emplace_back(static_cast<float>(rWM[0]), static_cast<float>(rWM[1]), static_cast<float>(rWM[2]));
        objectIds.emplace_back(object_id);
        if (method_ == cv::SOLVEPNP_ITERATIVE) {
            object_last_poses_[object_id] = std::make_tuple(cv::Vec3f(tvec), cv::Vec3f(rvec));
        }
    }

    auto result = std::make_shared<scv::Poses3D>();
    result->translations = std::move(outT);
    result->rotations = std::move(outR);
    result->labels = std::move(objectIds);
    result->source_frame = std::move(p2d->source_frame);
    return result;
}