#ifdef SUR_PLATFORM_VISIONOS

#include <SurrealityCV/module/video/visionos_main_camera_source.hpp>
#include <iostream>

scv::video::VisionOSMainCameraSource::VisionOSMainCameraSource(const std::string &json_config) : tss_{0, 0} {
    auto parsed_config = nlohmann::json::parse(json_config);

    // Get supplied ideal width and height or otherwise set it to the max int
    if (parsed_config.contains("width") && parsed_config["width"].is_number_integer()) {
        ideal_width_ = parsed_config["width"].get<int>();
    } else {
        ideal_width_ = std::numeric_limits<int>::max();
    }
    if (parsed_config.contains("height") && parsed_config["height"].is_number_integer()) {
        ideal_height_ = parsed_config["height"].get<int>();
    } else {
        ideal_height_ = std::numeric_limits<int>::max();
    }

    // Check that the frame provider is supported
    if (!ar_camera_frame_provider_is_supported()) {
        throw std::runtime_error("CameraFrameProvider is not supported");
    }

    // Create the ARKit session
    arkit_session_ = ar_session_create();
    if (arkit_session_ == nullptr) {
        throw std::runtime_error("Failed to create ARKit session.");
    }

    // Create the camera frame provider
    frame_provider_ = ar_camera_frame_provider_create();
    if (frame_provider_ == nullptr) {
        ar_release(arkit_session_);
        arkit_session_ = nullptr;
        throw std::runtime_error("Failed to create CameraFrameProvider.");
    }

    // Create world tracking provider and empty config
    world_tracking_config_ = ar_world_tracking_configuration_create();
    world_tracking_provider_ = ar_world_tracking_provider_create(world_tracking_config_);
    if (world_tracking_provider_ == nullptr) {
        ar_release(arkit_session_);
        arkit_session_ = nullptr;
        if (world_tracking_config_ != nullptr) {
            ar_release(world_tracking_config_);
        }
        world_tracking_config_ = nullptr;
        ar_release(frame_provider_);
        frame_provider_ = nullptr;
        throw std::runtime_error("Failed to create WorldTrackingProvider.");
    }

    // Create providers object and add the created providers
    providers_ = ar_data_providers_create();
    ar_data_providers_add_data_provider(providers_, reinterpret_cast<ar_data_provider_t>(world_tracking_provider_));
    ar_data_providers_add_data_provider(providers_, reinterpret_cast<ar_data_provider_t>(frame_provider_));

    // Start the ARKit session
    ar_session_run(arkit_session_, providers_);

    // Copy the video formats
    // ReSharper disable once CppLocalVariableMayBeConst
    ar_camera_video_formats_t available_formats = ar_camera_video_format_copy_supported_video_formats(
        ar_camera_type_main,
        ar_camera_position_left);
    // Create a struct for the best video format
    struct best_format_candidate {
        ar_camera_video_format_t format;
        const int ideal_width;
        const int ideal_height;
        int width_diff;
        int height_diff;
    };
    // Create best format object
    best_format_candidate best_format = {
        nullptr,
        ideal_width_,
        ideal_height_,
        std::numeric_limits<int>::max(),
        std::numeric_limits<int>::max()
    };

    // Create video format callback function
    auto video_format_cb = [](void* ctx, ar_camera_video_format_t format) {
        auto&[current_best, ideal_width, ideal_height, best_width_diff, best_height_diff] =
            *static_cast<struct best_format_candidate *>(ctx);
        // Get the size of this format
        auto [current_format_width, current_format_height] = ar_camera_video_format_get_frame_size(format);
        // Convert it to ints
        const auto current_frame_width = static_cast<long long>(current_format_width);
        const auto current_frame_height = static_cast<long long>(current_format_height);
        // Compute the diff against the ideal
        const long long current_width_diff = std::llabs(current_frame_width - static_cast<long long>(ideal_width));
        const long long current_height_diff = std::llabs(current_frame_height - static_cast<long long>(ideal_height));
        const long long current_total_diff = current_width_diff + current_height_diff;
        const long long best_total_diff = static_cast<long long>(best_width_diff) + static_cast<long long>(best_height_diff);
        // Check if this new frame size is better
        if (current_total_diff < best_total_diff) {
            // This is now the best format
            best_width_diff = static_cast<int>(current_width_diff);
            best_height_diff = static_cast<int>(current_height_diff);
            // If we already had a best format, release it
            if (current_best != nullptr) {
                ar_release(current_best);
            }
            current_best = format;
            // retain the format so we can release the list
            ar_retain(format);
        }
        // Continue iterating
        return true;
    };
    // Enumerate the video formats to get the best one
    ar_camera_video_formats_enumerate_video_formats_f(available_formats, &best_format, video_format_cb);

    // Check that we got the best format
    if (best_format.format == nullptr) {
        ar_release(available_formats);
        throw std::runtime_error("Failed to get camera video formats.");
    }
    video_format_ = best_format.format;
    ar_release(available_formats);

    // Create a dispatch queue
    // ReSharper disable once CppZeroConstantCanBeReplacedWithNullptr
    dq_attr_ = dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0);
    dq_ = dispatch_queue_create("SurrealityCV", dq_attr_);

    // Set up our frame details and allocate
    auto [format_width, format_height] = ar_camera_video_format_get_frame_size(video_format_);
    frame_width_ = static_cast<int>(format_width);
    frame_height_ = static_cast<int>(format_height);
    const float frame_dur = (ar_camera_video_format_get_minimum_frame_duration(video_format_) + ar_camera_video_format_get_maximum_frame_duration(video_format_)) / 2.0f;
    frame_rate_ = 1.0f / frame_dur;

    // Compute the timestamp offset (capture ts are in "boot time space" while surrealitycv ts are in "epoch time space")
    static mach_timebase_info_data_t tb;
    if (tb.denom == 0) {
        (void)mach_timebase_info(&tb);
    }
    uint64_t t = mach_absolute_time();
    double boot_now = static_cast<double>(t) * static_cast<double>(tb.numer) / static_cast<double>(tb.denom) / 1e9;
    const auto chrono_now = std::chrono::system_clock::now();
    const auto chrono_now_duration = chrono_now.time_since_epoch();
    std::chrono::duration<double> chrono_seconds_double = chrono_now_duration;
    const double epoch_now = chrono_seconds_double.count();
    // ts offset is in ms
    ts_offset_ = static_cast<long long>((epoch_now - boot_now) * 1000);

    // Create the frame callback thunk
    auto frame_callback_thunk = [] (void* ctx, ar_camera_frame_t frame) {
        auto* self = static_cast<VisionOSMainCameraSource*>(ctx);
        self->frame_callback(frame);
    };

    // Some last few setup items before we schedule
    // TSS assigned at the top because the IDE was confused
    intrinsics_ = cv::Mat(3, 3, CV_32F);
    intrinsics_set_ = false;
    frames_[0] = cv::Mat(frame_height_, frame_width_, CV_8UC1);
    frames_[1] = cv::Mat(frame_height_, frame_width_, CV_8UC1);
    poses_[0] = cv::Mat(4, 4, CV_32F);
    poses_[1] = cv::Mat(4, 4, CV_32F);
    write_index_ = 0;
    read_index_ = 0;

    // Schedule the frame update handler in the DQ
    ar_camera_frame_provider_set_update_handler_f(frame_provider_, video_format_, dq_, this, frame_callback_thunk);
    // Schedule the world tracking provider updates
    ar_world_tracking_provider_set_anchor_update_handler_f(world_tracking_provider_, dq_, nullptr, nullptr);
}

void scv::video::VisionOSMainCameraSource::frame_callback(ar_camera_frame_t frame) {
    // Where am I writing?
    cv::Mat& frame_buffer = frames_[write_index_];
    cv::Mat& pose = poses_[write_index_];
    long long& ts = tss_[write_index_];

    // Get the sample and the parameters
    ar_camera_frame_sample_t sample = ar_camera_frame_get_frame_sample(frame, ar_camera_position_left);
    ar_camera_frame_parameters_t parameters = ar_camera_frame_sample_get_camera_frame_parameters(sample);

    // Copy the frame
    CVPixelBufferRef pixel_buffer = ar_camera_frame_sample_get_pixel_buffer(sample);
    CVPixelBufferLockBaseAddress(pixel_buffer, kCVPixelBufferLock_ReadOnly);
    const auto* src = static_cast<const uint8_t*>(
        CVPixelBufferGetBaseAddressOfPlane(pixel_buffer, 0));
    const size_t src_stride = CVPixelBufferGetBytesPerRowOfPlane(pixel_buffer, 0);
    // We copy row by row because there might be padding (not experienced in testing, but safer)
    for (int y = 0; y < frame_height_; ++y) {
        std::memcpy(frame_buffer.ptr(y), src + y * src_stride, frame_width_);
    }
    CVPixelBufferUnlockBaseAddress(pixel_buffer, kCVPixelBufferLock_ReadOnly);

    // Get the device anchor position
    ar_device_anchor_t device_anchor = ar_device_anchor_create();
    CFTimeInterval capture_ts = ar_camera_frame_parameters_get_capture_timestamp(parameters);
    ts = static_cast<long long>(capture_ts * 1000) + ts_offset_;
    ar_device_anchor_query_status_t query_result = ar_world_tracking_provider_query_device_anchor_at_timestamp(world_tracking_provider_, capture_ts, device_anchor);
    if (query_result != ar_device_anchor_query_status_success) {
        // Don't set the frame to ready, since it's not (WorldTrackingProvider often lags CameraFrameProvider)
        ar_release(device_anchor);
        return;
    }
    // Compute the pose
    const auto head_pose = ar_device_anchor_get_origin_from_anchor_transform(device_anchor);
    const auto extrinsics = simd_inverse(ar_camera_frame_parameters_get_extrinsics(parameters));

    auto [computed_pose] = simd_mul(head_pose, extrinsics);

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            pose.at<float>(i, j) = computed_pose[j][i];
        }
    }
    // Free the anchor
    ar_release(device_anchor);

    // Check if I need to write intrinsics
    if (!intrinsics_set_) {
        auto [frame_intrinsics] = ar_camera_frame_parameters_get_intrinsics(parameters);
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                intrinsics_.at<float>(i, j) = frame_intrinsics[j][i];
            }
        }
        // There appears to be a bug in ARKit where intrinsics are transposed? I'm accounting for them fixing it in the future -GH
        if (intrinsics_.at<float>(2, 0) > 1e-6) {
            intrinsics_ = intrinsics_.t();
        }
        intrinsics_set_ = true;
    }

    // Ready to publish
    if (!frame_lock_.try_lock()) return;
    // Set the read index to what I just wrote
    read_index_ = write_index_;
    // Swap the write index
    write_index_ ^= 1;
    // Unlock the mutex
    frame_lock_.unlock();
    frame_cv_.notify_one();
}

std::shared_ptr<scv::DataPacket> scv::video::VisionOSMainCameraSource::process(std::shared_ptr<scv::DataPacket> input) {
    if (input != nullptr) {
        throw std::runtime_error("Input to source module was not nullptr.");
    }
    // Create a shared pointer to a frame
    std::shared_ptr<scv::Frame> frame = std::make_shared<scv::Frame>();

    // Acquire the mutex
    std::unique_lock<std::mutex> lock(frame_lock_);
    frame_cv_.wait(lock, [this]{return read_index_ != write_index_;});

    // Copy the frame mat into the frame
    frame->image = frames_[read_index_].clone();
    // Intrinsics should not change once initially set, hence we don't need to copy
    frame->intrinsics = intrinsics_;
    frame->extrinsics = poses_[read_index_].clone();
    frame->timestamp = tss_[read_index_];
    // visionOS extrinsics are right-handed
    frame->coordinate_convention = CoordinateConvention::RIGHT_HANDED;

    read_index_ ^= 1;
    return frame;
}

scv::video::VisionOSMainCameraSource::~VisionOSMainCameraSource() {
    // Avoid late callbacks/use after free
    ar_camera_frame_provider_set_update_handler_f(frame_provider_, video_format_, dq_, nullptr, nullptr);
    ar_world_tracking_provider_set_anchor_update_handler_f(world_tracking_provider_, dq_, nullptr, nullptr);

    ar_session_stop(arkit_session_);
    ar_release(arkit_session_);

    ar_release(providers_);
    ar_release(world_tracking_provider_);
    ar_release(world_tracking_config_);

    ar_release(frame_provider_);
    ar_release(video_format_);

    dispatch_release(dq_);
    dispatch_release(dq_attr_);
}

#endif