#include <ARKit/ARKit.h>
#ifdef SUR_PLATFORM_VISIONOS
#include <SurrealityCV/module/video/visionos_main_camera_source.hpp>

#include <ctime>
#include <cstring>
#include <chrono>

#include <CoreVideo/CVPixelBuffer.h>
#include <dispatch/dispatch.h>
#include <simd/types.h>
#include <sys/qos.h>


scv::video::VisionOSMainCameraSource::VisionOSMainCameraSource(const std::string& json_config) {
    // Initialize an AR session
    ar_session_ = ar_session_create();
    // Check to make sure we can access the camera frame provider
    if (!ar_camera_frame_provider_is_supported()) {
        available_ = false;
        return;
    }
    available_ = true;
    // Create the frame provider
    frame_provider_ = ar_camera_frame_provider_create();
    // Create our data providers
    data_providers_ = ar_data_providers_create();
    ar_data_providers_add_data_provider(data_providers_, (ar_data_provider_t)frame_provider_);
    // Start the AR session
    ar_session_run(ar_session_, data_providers_);
    // Check available video formats
    ar_camera_video_formats_t video_formats = ar_camera_video_format_copy_supported_video_formats(ar_camera_type_main, ar_camera_position_left);
    // We want to pick the format with the highest resolution, so we create a struct with format info
    struct format_candidate_info {
        CGFloat best_width;
        CGFloat best_height;
        ar_camera_video_format_t best_format;
    };
    // Start with all zeroes
    format_candidate_info format_candidate;
    format_candidate.best_width = 0;
    format_candidate.best_height = 0;
    format_candidate.best_format = nullptr;

    // Enumerate the available video formats and pick the largest one
    ar_camera_video_formats_enumerate_video_formats_f(video_formats, &format_candidate, [](void* context, ar_camera_video_format_t this_format) -> bool {
        format_candidate_info *candidate_info = (format_candidate_info*)context;
        CGSize sz = ar_camera_video_format_get_frame_size(this_format);
        if (sz.width > candidate_info->best_width || sz.height > candidate_info->best_height) {
            candidate_info->best_width = sz.width;
            candidate_info->best_height = sz.height;
            candidate_info->best_format = this_format;
        }
        return true;
    });
    // Save the best format information
    video_format_ = format_candidate.best_format;
    frame_width_ = (int)format_candidate.best_width;
    frame_height_ = (int)format_candidate.best_height;
    float frame_time = ar_camera_video_format_get_minimum_frame_duration(video_format_);
    frame_rate_ = 1.0f / frame_time;
    // Allocate the frame
    frame_lock_.lock();
    frame_ = cv::Mat(frame_height_, frame_width_, CV_8UC1);
    intrinsics_ = cv::Mat(3, 3, CV_32F);
    extrinsics_ = cv::Mat(4, 4, CV_32F);
    frame_lock_.unlock();
    // Get the concurrent global dispatch queue 
    dq_ = dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0);
    // Register the callback for the camera frame provider
    ar_camera_frame_provider_set_update_handler_f(frame_provider_, video_format_, dq_, this, (ar_camera_frame_update_handler_function_t)&frameCallback);
}

scv::video::VisionOSMainCameraSource::~VisionOSMainCameraSource() {
    ar_session_stop(ar_session_);
    ar_session_ = nullptr;
    frame_provider_ = nullptr;
    data_providers_ = nullptr;
    video_format_ = nullptr;
    dq_ = nullptr;
}


void scv::video::VisionOSMainCameraSource::frameCallback(void* context, ar_camera_frame_t camera_frame) {
    // Recover the this pointer
    scv::video::VisionOSMainCameraSource* this_ptr = (scv::video::VisionOSMainCameraSource*)context;
    // Lock the frame mutex (thread safety)
    this_ptr->frame_lock_.lock();
    // Save the current timestamp for the frame
    // Look, I'm happy chrono exists but boy is this a pain - G
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = now.time_since_epoch();
    long long ms_ts = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    this_ptr->ts_ = ms_ts;
    // Get the frame sample
    ar_camera_frame_sample_t sample = ar_camera_frame_get_primary_frame_sample(camera_frame);

    // Get the pixel buffer for the frame
    CVPixelBufferRef pix_buf = ar_camera_frame_sample_get_pixel_buffer(sample);
    // Ensure type is 4:2:0 YUV (we need YUV for copy efficiency)
    if (CVPixelBufferGetPixelFormatType(pix_buf) != kCVPixelFormatType_420YpCbCr8BiPlanarFullRange) {
        this_ptr->frame_lock_.unlock();
        return;
    }
    // Lock the pixel buffer base address
    CVPixelBufferLockBaseAddress(pix_buf, kCVPixelBufferLock_ReadOnly);
    void* base = CVPixelBufferGetBaseAddress(pix_buf);
    // Copy the data (yes, copy. As much as I would love to just set a reference here in the Mat, I'm afraid what would happen on deallocation of the Mat [that is, with the base address])
    std::memcpy(this_ptr->frame_.data, base, (this_ptr->frame_width_ * this_ptr->frame_height_));
    CVPixelBufferUnlockBaseAddress(pix_buf, kCVPixelBufferLock_ReadOnly);
    
    // Copy extrinsics and intrinsics
    ar_camera_frame_parameters_t frame_parameters = ar_camera_frame_sample_get_camera_frame_parameters(sample);
    simd_float3x3 intr = ar_camera_frame_parameters_get_intrinsics(frame_parameters);
    simd_float4x4 extr = ar_camera_frame_parameters_get_extrinsics(frame_parameters);
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            this_ptr->intrinsics_.at<float>(row, col) = intr.columns[col][row];
        }
    } 
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            this_ptr->intrinsics_.at<float>(row, col) = extr.columns[col][row];
        }
    }
    this_ptr->frame_lock_.unlock();
}

std::shared_ptr<scv::DataPacket> scv::video::VisionOSMainCameraSource::process(
    std::shared_ptr<scv::DataPacket> input) {
  if (input != nullptr) {
    throw std::runtime_error("Input to source module was not nullptr.");
  }
  // Create a shared pointer to a frame
  std::shared_ptr<scv::Frame> frame = std::make_shared<scv::Frame>();

  frame_lock_.lock();
  frame->image = frame_.clone();
  frame->intrinsics = intrinsics_.clone();
  frame->extrinsics = extrinsics_.clone();
  frame->timestamp = ts_;
  frame_lock_.unlock();

  return frame;
}

#endif