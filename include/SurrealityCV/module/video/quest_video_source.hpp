#pragma once
#ifdef SUR_PLATFORM_QUEST

#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>

#include <camera/NdkCameraDevice.h>
#include <camera/NdkCameraManager.h>
#include <camera/NdkCameraCaptureSession.h>
#include <camera/NdkCaptureRequest.h>
#include <media/NdkImageReader.h>
#include <android/native_window.h>

#define XR_USE_PLATFORM_ANDROID
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>

#include <nlohmann/json.hpp>

namespace scv::video {

class QuestVideoSource final : public scv::Module {
public:
    explicit QuestVideoSource(const std::string& json_config);

    ~QuestVideoSource() override;

    [[nodiscard]] scv::DataType inputType() const override { return TYPE_NONE; }
    [[nodiscard]] scv::DataType outputType() const override { return TYPE_FRAME; }

    std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;

private:
    // NDK Camera2 callbacks
    static void on_image_available(void* ctx, AImageReader* reader);
    static void on_camera_disconnected(void* ctx, ACameraDevice* device);
    static void on_camera_error(void* ctx, ACameraDevice* device, int error);
    static void on_session_ready(void* ctx, ACameraCaptureSession* session);
    static void on_session_active(void* ctx, ACameraCaptureSession* session);
    static void on_session_closed(void* ctx, ACameraCaptureSession* session);

    void handle_frame(AImage* image);
    void open_camera_and_start();
    void shutdown_camera();
    void initialize_openxr_spaces(const std::string& tracking_origin);
    void shutdown_openxr_spaces();
    bool locate_view_pose(int64_t monotonic_ns, cv::Mat& out_view_to_world);

    // Config
    int ideal_width_ = 0;
    int ideal_height_ = 0;
    std::string camera_id_;
    cv::Mat camera_to_head_;  // 4x4 row-major, OpenXR right-handed

    // Per-frame metadata
    int frame_width_ = 0;
    int frame_height_ = 0;
    cv::Mat intrinsics_;  // 3x3 fixed, supplied by C# from PassthroughCameraUtils

    // NDK Camera2 handles
    ACameraManager* camera_manager_ = nullptr;
    ACameraDevice* camera_device_ = nullptr;
    AImageReader* image_reader_ = nullptr;
    ANativeWindow* image_window_ = nullptr;
    ACameraOutputTarget* output_target_ = nullptr;
    ACaptureRequest* capture_request_ = nullptr;
    ACaptureSessionOutputContainer* output_container_ = nullptr;
    ACaptureSessionOutput* session_output_ = nullptr;
    ACameraCaptureSession* capture_session_ = nullptr;

    ACameraDevice_StateCallbacks device_callbacks_ {};
    ACameraCaptureSession_stateCallbacks session_callbacks_ {};
    AImageReader_ImageListener image_listener_ {};

    // OpenXR handles
    XrInstance xr_instance_ = XR_NULL_HANDLE;
    XrSession xr_session_ = XR_NULL_HANDLE;
    XrSpace world_space_ = XR_NULL_HANDLE;
    XrSpace view_space_ = XR_NULL_HANDLE;

    // OpenXR proc addrs (loaded via xrGetInstanceProcAddr to avoid linking
    // a specific loader version)
    PFN_xrGetInstanceProcAddr xr_get_instance_proc_addr_ = nullptr;
    PFN_xrLocateSpace xr_locate_space_ = nullptr;
    PFN_xrCreateReferenceSpace xr_create_reference_space_ = nullptr;
    PFN_xrDestroySpace xr_destroy_space_ = nullptr;
    PFN_xrConvertTimespecTimeToTimeKHR xr_convert_timespec_time_ = nullptr;

    // Double-buffered output
    cv::Mat frames_[2];
    long long tss_[2] {0, 0};
    cv::Mat poses_[2];

    int write_index_ = 0;
    int read_index_ = 0;

    std::mutex frame_lock_;
    std::condition_variable frame_cv_;
    std::atomic<bool> shutting_down_ {false};
    std::atomic<bool> first_frame_published_ {false};
};

REGISTER_MODULE(QuestVideoSource);

}  // namespace scv::video

#endif
