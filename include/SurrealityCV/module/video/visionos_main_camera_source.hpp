#ifdef SUR_PLATFORM_VISIONOS
#pragma once
#include <mutex>
#include <ctime>

#include <ARKit/session.h>
#include <ARKit/camera_frame_provider.h>
#include <dispatch/dispatch.h>

#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>

namespace scv {
namespace video {

class VisionOSMainCameraSource : public scv::Module {
public:
    /**
     * @brief Construct a new VisionOS Main Camera Source object
     * 
     * @param json_config JSON configuration information (ignored in current version)
     */
    VisionOSMainCameraSource(const std::string& json_config = "");

    /**
     * @brief Destructor to stop the ARSession
     * 
     */
    ~VisionOSMainCameraSource();

    scv::DataType inputType() const override { return TYPE_NONE; }
    scv::DataType outputType() const override { return TYPE_FRAME; }

    /**
     * @brief The callback function called by ARKit whenever a frame is obtained from the main camera.
     * 
     * @param context A pointer to a `VisionOSMainCameraSource` object cast to a `void*` for ARKit typing compatability. 
     * @param camera_frame The frame captured from the main camera
     */
    static void frameCallback(void* context, ar_camera_frame_t camera_frame);
    
    std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;
private:
    bool available_;
    ar_session_t ar_session_;
    ar_camera_frame_provider_t frame_provider_;
    ar_data_providers_t data_providers_;
    ar_camera_video_format_t video_format_;
    
    dispatch_queue_t dq_;
    std::mutex frame_lock_;
    
    cv::Mat frame_;
    long long ts_;
    cv::Mat intrinsics_;
    cv::Mat extrinsics_;

    int frame_width_;
    int frame_height_;
    float frame_rate_;
};
REGISTER_MODULE(VisionOSMainCameraSource);

}
}

#endif