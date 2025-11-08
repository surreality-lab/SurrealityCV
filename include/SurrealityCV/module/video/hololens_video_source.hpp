#pragma once
#ifdef SUR_PLATFORM_HOLOLENS
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>

// So numeric limits breaks if I don't do this and I kinda don't wanna use climits... - GH
#define NOMINMAX
#include <unknwn.h>
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Perception.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Capture.h>
#include <winrt/windows.media.capture.frames.h>
#include <winrt/Windows.Devices.Enumeration.h>
#include <winrt/windows.media.devices.core.h>
#include <winrt/windows.perception.spatial.h>
#include <winrt/windows.media.mediaproperties.h>
#include <winrt/Windows.Graphics.Imaging.h>

#include <nlohmann/json.hpp>

namespace scv::video {
	using namespace winrt::Windows::Media::Capture;
	using namespace winrt::Windows::Media::Capture::Frames;
	using namespace winrt::Windows::Media::Devices::Core;
	using namespace winrt::Windows::Perception::Spatial;
	using namespace winrt::Windows::Devices::Enumeration;
	using namespace winrt::Windows::Media::MediaProperties;
	using namespace winrt::Windows::Graphics::Imaging;


	class HoloLens2VideoSource final : public scv::Module, public std::enable_shared_from_this<HoloLens2VideoSource> {
	public:
		explicit HoloLens2VideoSource(const std::string& json_config);

		HoloLens2VideoSource(int ideal_width, int ideal_height);

		~HoloLens2VideoSource();

		[[nodiscard]] scv::DataType inputType() const override {return TYPE_NONE;}
		[[nodiscard]] scv::DataType outputType() const override {return TYPE_FRAME;}

		std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;

	private:
		static constexpr int64_t TICKS_BETWEEN_EPOCHS = 116444736000000000LL;

		winrt::fire_and_forget initialize_camera();
		void frame_callback(MediaFrameReference frame);

		int ideal_width_ = std::numeric_limits<int>::max();
		int ideal_height_ = std::numeric_limits<int>::max();

		int frame_width_ = 0;
		int frame_height_ = 0;
		float frame_rate_ = .0f;

		MediaCapture capture_ {nullptr};
		MediaFrameReader frame_reader_ {nullptr};
		MediaFrameSourceInfo source_info_ {nullptr};
		winrt::event_token frame_arrived_handler_ {};
		SpatialCoordinateSystem unity_cs_ {nullptr};

		// Frame data
		bool intrinsics_set_ = false;
		cv::Mat intrinsics_;

		cv::Mat frames_[2];
		long long tss_[2];
		cv::Mat poses_[2];

		// Which frames to read and write from
		int write_index_ = 0;
		int read_index_ = 0;

		// Synchronization
		std::mutex frame_lock_;
		std::condition_variable frame_cv_;

	};
}


#endif