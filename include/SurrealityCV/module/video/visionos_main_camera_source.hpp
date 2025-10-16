#pragma once
#ifdef SUR_PLATFORM_VISIONOS

#include <ARKit/ARKit.h>
#include <mach/mach_time.h>
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>
#include <nlohmann/json.hpp>


namespace scv::video {

class VisionOSMainCameraSource final : public scv::Module {
public:
    /**
     * @brief Construct a new VisionOS Main Camera Source object
     * 
     * @param json_config JSON configuration information (ignored in current version)
     */
    explicit VisionOSMainCameraSource(const std::string& json_config = "");

    /**
     * @brief Destructor to stop the ARSession
     * 
     */
    ~VisionOSMainCameraSource() override;

    [[nodiscard]] scv::DataType inputType() const override { return TYPE_NONE; }
    [[nodiscard]] scv::DataType outputType() const override { return TYPE_FRAME; }

    
    std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;

    void frame_callback(ar_camera_frame_t frame);
private:
    int ideal_width_;
    int ideal_height_;

    // Frame provider data
    ar_camera_frame_provider_t frame_provider_;
    ar_camera_video_format_t video_format_;

    // World tracking provider data
    ar_world_tracking_configuration_t world_tracking_config_;
    ar_world_tracking_provider_t world_tracking_provider_;

    // ARKit providers and session
    ar_data_providers_t providers_;
    ar_session_t arkit_session_;

    // Dispatch queue
    dispatch_queue_attr_t dq_attr_;
    dispatch_queue_t dq_;

    // Global information about the frames
    int frame_width_;
    int frame_height_;
    float frame_rate_;
    long long ts_offset_;

    // Frame data
    bool intrinsics_set_;
    cv::Mat intrinsics_;

    cv::Mat frames_[2];
    long long tss_[2];
    cv::Mat poses_[2];

    // Which frames to read and write from
    int write_index_;
    int read_index_;

    // Synchronization
    std::mutex frame_lock_;
    std::condition_variable frame_cv_;
};
REGISTER_MODULE(VisionOSMainCameraSource);

}


#endif