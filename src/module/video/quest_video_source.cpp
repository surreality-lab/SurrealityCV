#ifdef SUR_PLATFORM_QUEST
#include <SurrealityCV/module/video/quest_video_source.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <ctime>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace scv::video {

namespace {

cv::Mat parse_matrix(const nlohmann::json& j, const int rows, const int cols) {
    if (!j.is_array() || j.size() != static_cast<size_t>(rows * cols)) {
        throw std::runtime_error("Expected JSON array of length " + std::to_string(rows * cols));
    }
    cv::Mat m(rows, cols, CV_32F);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            m.at<float>(r, c) = j[r * cols + c].get<float>();
        }
    }
    return m;
}

void xr_pose_to_mat4(const XrPosef& pose, cv::Mat& out) {
    const float x = pose.orientation.x;
    const float y = pose.orientation.y;
    const float z = pose.orientation.z;
    const float w = pose.orientation.w;

    const float xx = x * x, yy = y * y, zz = z * z;
    const float xy = x * y, xz = x * z, yz = y * z;
    const float wx = w * x, wy = w * y, wz = w * z;

    out.at<float>(0, 0) = 1.0f - 2.0f * (yy + zz);
    out.at<float>(0, 1) = 2.0f * (xy - wz);
    out.at<float>(0, 2) = 2.0f * (xz + wy);
    out.at<float>(0, 3) = pose.position.x;
    out.at<float>(1, 0) = 2.0f * (xy + wz);
    out.at<float>(1, 1) = 1.0f - 2.0f * (xx + zz);
    out.at<float>(1, 2) = 2.0f * (yz - wx);
    out.at<float>(1, 3) = pose.position.y;
    out.at<float>(2, 0) = 2.0f * (xz - wy);
    out.at<float>(2, 1) = 2.0f * (yz + wx);
    out.at<float>(2, 2) = 1.0f - 2.0f * (xx + yy);
    out.at<float>(2, 3) = pose.position.z;
    out.at<float>(3, 0) = 0.0f;
    out.at<float>(3, 1) = 0.0f;
    out.at<float>(3, 2) = 0.0f;
    out.at<float>(3, 3) = 1.0f;
}

int64_t monotonic_to_realtime_offset_ns() {
    struct timespec mono{}, real{};
    clock_gettime(CLOCK_MONOTONIC, &mono);
    clock_gettime(CLOCK_REALTIME, &real);
    const int64_t mono_ns = static_cast<int64_t>(mono.tv_sec) * 1'000'000'000LL + mono.tv_nsec;
    const int64_t real_ns = static_cast<int64_t>(real.tv_sec) * 1'000'000'000LL + real.tv_nsec;
    return real_ns - mono_ns;
}

template <typename Fn>
Fn load_xr_proc(PFN_xrGetInstanceProcAddr getter, XrInstance instance, const char* name) {
    PFN_xrVoidFunction fn = nullptr;
    const XrResult r = getter(instance, name, &fn);
    if (r != XR_SUCCESS || !fn) {
        throw std::runtime_error(std::string("xrGetInstanceProcAddr failed for ") + name);
    }
    return reinterpret_cast<Fn>(fn);
}

// Persisted across frames so wall-clock timestamps stay stable.
int64_t g_ts_offset_ns = 0;

}  // namespace

QuestVideoSource::QuestVideoSource(const std::string& json_config) {
    auto cfg = nlohmann::json::parse(json_config);

    ideal_width_ = cfg.value("width", std::numeric_limits<int>::max());
    ideal_height_ = cfg.value("height", std::numeric_limits<int>::max());
    camera_id_ = cfg.value("camera_id", std::string("0"));

    if (!cfg.contains("intrinsics") || !cfg.contains("camera_to_head_extrinsics")) {
        throw std::runtime_error(
            "QuestVideoSource requires 'intrinsics' (3x3) and "
            "'camera_to_head_extrinsics' (4x4) in config");
    }
    intrinsics_ = parse_matrix(cfg["intrinsics"], 3, 3);
    camera_to_head_ = parse_matrix(cfg["camera_to_head_extrinsics"], 4, 4);

    if (!cfg.contains("xr_instance") || !cfg.contains("xr_session") ||
        !cfg.contains("xr_get_instance_proc_addr")) {
        throw std::runtime_error(
            "QuestVideoSource requires 'xr_instance', 'xr_session', "
            "and 'xr_get_instance_proc_addr' in config");
    }
    xr_instance_ = reinterpret_cast<XrInstance>(
        static_cast<uintptr_t>(cfg["xr_instance"].get<int64_t>()));
    xr_session_ = reinterpret_cast<XrSession>(
        static_cast<uintptr_t>(cfg["xr_session"].get<int64_t>()));
    xr_get_instance_proc_addr_ = reinterpret_cast<PFN_xrGetInstanceProcAddr>(
        static_cast<uintptr_t>(cfg["xr_get_instance_proc_addr"].get<int64_t>()));

    const std::string tracking_origin = cfg.value("tracking_origin", std::string("local"));

    g_ts_offset_ns = monotonic_to_realtime_offset_ns();

    poses_[0] = cv::Mat::eye(4, 4, CV_32F);
    poses_[1] = cv::Mat::eye(4, 4, CV_32F);

    initialize_openxr_spaces(tracking_origin);
    open_camera_and_start();
}

QuestVideoSource::~QuestVideoSource() {
    shutting_down_.store(true);
    {
        // Wake any blocked process() call.
        std::lock_guard<std::mutex> lk(frame_lock_);
    }
    frame_cv_.notify_all();

    shutdown_camera();
    shutdown_openxr_spaces();
}

void QuestVideoSource::initialize_openxr_spaces(const std::string& tracking_origin) {
    xr_locate_space_ = load_xr_proc<PFN_xrLocateSpace>(
        xr_get_instance_proc_addr_, xr_instance_, "xrLocateSpace");
    xr_create_reference_space_ = load_xr_proc<PFN_xrCreateReferenceSpace>(
        xr_get_instance_proc_addr_, xr_instance_, "xrCreateReferenceSpace");
    xr_destroy_space_ = load_xr_proc<PFN_xrDestroySpace>(
        xr_get_instance_proc_addr_, xr_instance_, "xrDestroySpace");
    xr_convert_timespec_time_ = load_xr_proc<PFN_xrConvertTimespecTimeToTimeKHR>(
        xr_get_instance_proc_addr_, xr_instance_, "xrConvertTimespecTimeToTimeKHR");

    XrReferenceSpaceCreateInfo view_info{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    view_info.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
    view_info.poseInReferenceSpace.orientation = {0.0f, 0.0f, 0.0f, 1.0f};
    view_info.poseInReferenceSpace.position = {0.0f, 0.0f, 0.0f};
    if (xr_create_reference_space_(xr_session_, &view_info, &view_space_) != XR_SUCCESS) {
        throw std::runtime_error("xrCreateReferenceSpace VIEW failed");
    }

    XrReferenceSpaceCreateInfo world_info{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    world_info.referenceSpaceType = (tracking_origin == "stage")
        ? XR_REFERENCE_SPACE_TYPE_STAGE
        : XR_REFERENCE_SPACE_TYPE_LOCAL;
    world_info.poseInReferenceSpace.orientation = {0.0f, 0.0f, 0.0f, 1.0f};
    world_info.poseInReferenceSpace.position = {0.0f, 0.0f, 0.0f};
    if (xr_create_reference_space_(xr_session_, &world_info, &world_space_) != XR_SUCCESS) {
        throw std::runtime_error("xrCreateReferenceSpace world failed");
    }
}

void QuestVideoSource::shutdown_openxr_spaces() {
    if (xr_destroy_space_) {
        if (view_space_ != XR_NULL_HANDLE) {
            xr_destroy_space_(view_space_);
            view_space_ = XR_NULL_HANDLE;
        }
        if (world_space_ != XR_NULL_HANDLE) {
            xr_destroy_space_(world_space_);
            world_space_ = XR_NULL_HANDLE;
        }
    }
}

void QuestVideoSource::open_camera_and_start() {
    camera_manager_ = ACameraManager_create();
    if (!camera_manager_) throw std::runtime_error("ACameraManager_create failed");

    ACameraMetadata* characteristics = nullptr;
    if (ACameraManager_getCameraCharacteristics(camera_manager_, camera_id_.c_str(),
                                                &characteristics) != ACAMERA_OK) {
        throw std::runtime_error("Failed to get camera characteristics for id=" + camera_id_);
    }

    ACameraMetadata_const_entry entry{};
    if (ACameraMetadata_getConstEntry(characteristics,
                                      ACAMERA_SCALER_AVAILABLE_STREAM_CONFIGURATIONS,
                                      &entry) != ACAMERA_OK) {
        ACameraMetadata_free(characteristics);
        throw std::runtime_error("Failed to read stream configurations");
    }

    int best_w = 0;
    int best_h = 0;
    int64_t best_delta = std::numeric_limits<int64_t>::max();
    for (uint32_t i = 0; i + 3 < entry.count; i += 4) {
        const int32_t format = entry.data.i32[i + 0];
        const int32_t w = entry.data.i32[i + 1];
        const int32_t h = entry.data.i32[i + 2];
        const int32_t io = entry.data.i32[i + 3];
        if (io != ACAMERA_SCALER_AVAILABLE_STREAM_CONFIGURATIONS_OUTPUT) continue;
        if (format != AIMAGE_FORMAT_YUV_420_888) continue;
        const int64_t dw = std::llabs(static_cast<int64_t>(ideal_width_) - w);
        const int64_t dh = std::llabs(static_cast<int64_t>(ideal_height_) - h);
        const int64_t d = dw + dh;
        if (d < best_delta) {
            best_delta = d;
            best_w = w;
            best_h = h;
        }
    }
    ACameraMetadata_free(characteristics);

    if (best_w == 0 || best_h == 0) {
        throw std::runtime_error("No YUV_420_888 output configuration available on camera " + camera_id_);
    }
    frame_width_ = best_w;
    frame_height_ = best_h;

    frames_[0] = cv::Mat(frame_height_, frame_width_, CV_8UC1);
    frames_[1] = cv::Mat(frame_height_, frame_width_, CV_8UC1);

    if (AImageReader_new(frame_width_, frame_height_, AIMAGE_FORMAT_YUV_420_888, /*maxImages=*/4,
                         &image_reader_) != AMEDIA_OK) {
        throw std::runtime_error("AImageReader_new failed");
    }

    image_listener_.context = this;
    image_listener_.onImageAvailable = &QuestVideoSource::on_image_available;
    AImageReader_setImageListener(image_reader_, &image_listener_);

    if (AImageReader_getWindow(image_reader_, &image_window_) != AMEDIA_OK) {
        throw std::runtime_error("AImageReader_getWindow failed");
    }

    device_callbacks_.context = this;
    device_callbacks_.onDisconnected = &QuestVideoSource::on_camera_disconnected;
    device_callbacks_.onError = &QuestVideoSource::on_camera_error;

    if (ACameraManager_openCamera(camera_manager_, camera_id_.c_str(),
                                  &device_callbacks_, &camera_device_) != ACAMERA_OK) {
        throw std::runtime_error("ACameraManager_openCamera failed for id=" + camera_id_);
    }

    if (ACameraDevice_createCaptureRequest(camera_device_, TEMPLATE_PREVIEW,
                                           &capture_request_) != ACAMERA_OK) {
        throw std::runtime_error("ACameraDevice_createCaptureRequest failed");
    }

    if (ACameraOutputTarget_create(image_window_, &output_target_) != ACAMERA_OK) {
        throw std::runtime_error("ACameraOutputTarget_create failed");
    }
    if (ACaptureRequest_addTarget(capture_request_, output_target_) != ACAMERA_OK) {
        throw std::runtime_error("ACaptureRequest_addTarget failed");
    }

    if (ACaptureSessionOutputContainer_create(&output_container_) != ACAMERA_OK) {
        throw std::runtime_error("ACaptureSessionOutputContainer_create failed");
    }
    if (ACaptureSessionOutput_create(image_window_, &session_output_) != ACAMERA_OK) {
        throw std::runtime_error("ACaptureSessionOutput_create failed");
    }
    if (ACaptureSessionOutputContainer_add(output_container_, session_output_) != ACAMERA_OK) {
        throw std::runtime_error("ACaptureSessionOutputContainer_add failed");
    }

    session_callbacks_.context = this;
    session_callbacks_.onActive = &QuestVideoSource::on_session_active;
    session_callbacks_.onReady = &QuestVideoSource::on_session_ready;
    session_callbacks_.onClosed = &QuestVideoSource::on_session_closed;

    if (ACameraDevice_createCaptureSession(camera_device_, output_container_,
                                           &session_callbacks_, &capture_session_) != ACAMERA_OK) {
        throw std::runtime_error("ACameraDevice_createCaptureSession failed");
    }

    if (ACameraCaptureSession_setRepeatingRequest(capture_session_, /*cb=*/nullptr,
                                                  /*numRequests=*/1, &capture_request_,
                                                  /*captureSequenceId=*/nullptr) != ACAMERA_OK) {
        throw std::runtime_error("ACameraCaptureSession_setRepeatingRequest failed");
    }
}

void QuestVideoSource::shutdown_camera() {
    if (capture_session_) {
        ACameraCaptureSession_stopRepeating(capture_session_);
        ACameraCaptureSession_close(capture_session_);
        capture_session_ = nullptr;
    }
    if (output_container_) {
        ACaptureSessionOutputContainer_free(output_container_);
        output_container_ = nullptr;
    }
    if (session_output_) {
        ACaptureSessionOutput_free(session_output_);
        session_output_ = nullptr;
    }
    if (output_target_) {
        ACameraOutputTarget_free(output_target_);
        output_target_ = nullptr;
    }
    if (capture_request_) {
        ACaptureRequest_free(capture_request_);
        capture_request_ = nullptr;
    }
    if (camera_device_) {
        ACameraDevice_close(camera_device_);
        camera_device_ = nullptr;
    }
    if (image_reader_) {
        AImageReader_delete(image_reader_);
        image_reader_ = nullptr;
        image_window_ = nullptr;  // owned by image_reader_
    }
    if (camera_manager_) {
        ACameraManager_delete(camera_manager_);
        camera_manager_ = nullptr;
    }
}

bool QuestVideoSource::locate_view_pose(const int64_t monotonic_ns, cv::Mat& out_view_to_world) {
    if (!xr_locate_space_ || !xr_convert_timespec_time_) return false;

    struct timespec ts{};
    ts.tv_sec = static_cast<time_t>(monotonic_ns / 1'000'000'000LL);
    ts.tv_nsec = static_cast<long>(monotonic_ns % 1'000'000'000LL);

    XrTime xr_time = 0;
    if (xr_convert_timespec_time_(xr_instance_, &ts, &xr_time) != XR_SUCCESS) {
        return false;
    }

    XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
    if (xr_locate_space_(view_space_, world_space_, xr_time, &location) != XR_SUCCESS) {
        return false;
    }

    constexpr XrSpaceLocationFlags required =
        XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT;
    if ((location.locationFlags & required) != required) return false;

    out_view_to_world = cv::Mat(4, 4, CV_32F);
    xr_pose_to_mat4(location.pose, out_view_to_world);
    return true;
}

void QuestVideoSource::on_image_available(void* ctx, AImageReader* reader) {
    auto* self = static_cast<QuestVideoSource*>(ctx);
    if (!self || self->shutting_down_.load()) return;

    AImage* image = nullptr;
    const media_status_t mr = AImageReader_acquireLatestImage(reader, &image);
    if (mr != AMEDIA_OK || !image) return;
    self->handle_frame(image);
    AImage_delete(image);
}

void QuestVideoSource::handle_frame(AImage* image) {
    int64_t timestamp_ns = 0;
    if (AImage_getTimestamp(image, &timestamp_ns) != AMEDIA_OK) return;

    uint8_t* y_data = nullptr;
    int y_len = 0;
    if (AImage_getPlaneData(image, /*planeIdx=*/0, &y_data, &y_len) != AMEDIA_OK || !y_data) return;

    int row_stride = 0;
    int pixel_stride = 0;
    AImage_getPlaneRowStride(image, 0, &row_stride);
    AImage_getPlanePixelStride(image, 0, &pixel_stride);

    int32_t actual_w = frame_width_;
    int32_t actual_h = frame_height_;
    AImage_getWidth(image, &actual_w);
    AImage_getHeight(image, &actual_h);
    if (actual_w != frame_width_ || actual_h != frame_height_) {
        // Frame size shifted underneath us; skip rather than scribble out of bounds.
        return;
    }

    cv::Mat& target = frames_[write_index_];
    if (pixel_stride == 1) {
        for (int row = 0; row < actual_h; ++row) {
            std::memcpy(target.ptr(row), y_data + row * row_stride, actual_w);
        }
    } else {
        for (int row = 0; row < actual_h; ++row) {
            uint8_t* dst = target.ptr(row);
            const uint8_t* src = y_data + row * row_stride;
            for (int col = 0; col < actual_w; ++col) {
                dst[col] = src[col * pixel_stride];
            }
        }
    }

    cv::Mat view_to_world;
    if (!locate_view_pose(timestamp_ns, view_to_world)) {
        // Pose not yet trackable — drop this frame rather than emit a stale one.
        return;
    }
    poses_[write_index_] = view_to_world * camera_to_head_;

    tss_[write_index_] = (timestamp_ns + g_ts_offset_ns) / 1'000'000;

    {
        std::lock_guard<std::mutex> lk(frame_lock_);
        read_index_ = write_index_;
        write_index_ ^= 1;
        first_frame_published_.store(true);
    }
    frame_cv_.notify_one();
}

std::shared_ptr<scv::DataPacket> QuestVideoSource::process(std::shared_ptr<scv::DataPacket> input) {
    if (input != nullptr) {
        throw std::runtime_error("Input to source module was not nullptr.");
    }

    auto frame = std::make_shared<scv::Frame>();

    std::unique_lock<std::mutex> lk(frame_lock_);
    frame_cv_.wait(lk, [this] {
        return read_index_ != write_index_ || shutting_down_.load();
    });

    if (shutting_down_.load()) {
        throw std::runtime_error("QuestVideoSource shutting down");
    }

    frame->image = frames_[read_index_].clone();
    frame->intrinsics = intrinsics_;
    frame->extrinsics = poses_[read_index_].clone();
    frame->timestamp = tss_[read_index_];
    frame->coordinate_convention = CoordinateConvention::RIGHT_HANDED;

    read_index_ ^= 1;
    return frame;
}

// Camera2 lifecycle callbacks — required to be set, but no recovery logic for now.
void QuestVideoSource::on_camera_disconnected(void* /*ctx*/, ACameraDevice* /*device*/) {}
void QuestVideoSource::on_camera_error(void* /*ctx*/, ACameraDevice* /*device*/, int /*err*/) {}
void QuestVideoSource::on_session_active(void* /*ctx*/, ACameraCaptureSession* /*session*/) {}
void QuestVideoSource::on_session_ready(void* /*ctx*/, ACameraCaptureSession* /*session*/) {}
void QuestVideoSource::on_session_closed(void* /*ctx*/, ACameraCaptureSession* /*session*/) {}

}  // namespace scv::video

#endif  // SUR_PLATFORM_QUEST
