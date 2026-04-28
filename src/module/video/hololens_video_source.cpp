//
// Created by Griffin on 11/6/2025.
//
#ifdef SUR_PLATFORM_HOLOLENS
#include <SurrealityCV/module/video/hololens_video_source.hpp>

#include <winrt/Windows.Devices.Enumeration.h>
#include <winrt/Windows.Media.Devices.Core.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Perception.h>
#include <winrt/Windows.Perception.Spatial.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Capture.h>
#include <winrt/Windows.Media.MediaProperties.h>

namespace wfc  = winrt::Windows::Foundation;
namespace wps  = winrt::Windows::Perception::Spatial;
namespace wmc  = winrt::Windows::Media::Capture;
namespace wmcf = winrt::Windows::Media::Capture::Frames;
namespace wmmp = winrt::Windows::Media::MediaProperties;
namespace wde  = winrt::Windows::Devices::Enumeration;
namespace wgi  = winrt::Windows::Graphics::Imaging;

scv::video::HoloLens2VideoSource::HoloLens2VideoSource(const int ideal_width, const int ideal_height)
{
    try
    {
        winrt::init_apartment(winrt::apartment_type::single_threaded);
    }
    catch (winrt::hresult_error const& ex) {}

    ideal_width_ = ideal_width;
    ideal_height_ = ideal_height;

    initialize_camera();
}

scv::video::HoloLens2VideoSource::~HoloLens2VideoSource()
{
    try
    {
        // Revoke the handler
        if (frame_reader_ && frame_arrived_handler_.value)
        {
            frame_reader_.FrameArrived(frame_arrived_handler_);
            frame_arrived_handler_.value = 0;
        }

        // Stop the reader synchronously (anybody have a better idea?)
        if (frame_reader_)
        {
            frame_reader_.StopAsync().get();
            frame_reader_.Close();
        }

        if (capture_)
        {
            capture_.Close();
            capture_ = nullptr;
        }
    } catch (...) {}
}


#pragma push_macro("max")
#pragma push_macro("min")
#undef max
#undef min
scv::video::HoloLens2VideoSource::HoloLens2VideoSource(const std::string& json_config)
{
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

    // Check if we have a spatial coordinate system
    if (parsed_config.contains("spatial_coordinate_system") && parsed_config["spatial_coordinate_system"].is_number_integer())
    {
        // Pointer is shipped as a 64-bit integer (signed on the C# side because
        // Unity's JsonUtility doesn't reliably round-trip ulong). Reinterpret the
        // bit pattern as an IUnknown* via uintptr_t.
        const auto unk_ptr_num = parsed_config["spatial_coordinate_system"].get<int64_t>();
        auto *unk_ptr = reinterpret_cast<IUnknown*>(static_cast<uintptr_t>(unk_ptr_num));
        // Now we take ownership of the reference
        if (unk_ptr)
        {
            winrt::com_ptr<IUnknown> unk = nullptr;
            unk.attach(unk_ptr);
            unity_cs_ = unk.as<wps::SpatialCoordinateSystem>();
        } else
        {
            unity_cs_ = wps::SpatialLocator::GetDefault()
            .CreateStationaryFrameOfReferenceAtCurrentLocation()
            .CoordinateSystem();
        }
    } else
    {
        // Just like initialize it here
        unity_cs_ = wps::SpatialLocator::GetDefault()
        .CreateStationaryFrameOfReferenceAtCurrentLocation()
        .CoordinateSystem();
    }

    initialize_camera();
}
#pragma pop_macro("max")
#pragma pop_macro("min")

winrt::fire_and_forget scv::video::HoloLens2VideoSource::initialize_camera()
{
    // Enumerate the available media frame source groups
    const auto groups = co_await wmcf::MediaFrameSourceGroup::FindAllAsync();

    wmcf::MediaFrameSourceGroup chosen_group { nullptr };
    for (const wmcf::MediaFrameSourceGroup& group : groups)
    {
        // Now we look at the available source infos within this group
        for (auto const& source_info : group.SourceInfos())
        {
            // Skip non-preview, non-color devices
            if (source_info.MediaStreamType() != wmc::MediaStreamType::VideoPreview || source_info.SourceKind() != wmcf::MediaFrameSourceKind::Color)
                continue;
            // Skip devices that are virtual or aren't on the front
            auto deviceInformation = source_info.DeviceInformation();
            if (!deviceInformation || !deviceInformation.EnclosureLocation())
                continue;
            if (deviceInformation.EnclosureLocation().Panel() != wde::Panel::Front)
                continue;
            // Hey, we found the front camera!
            chosen_group = group;
            source_info_ = source_info;
            break;
        }
        if (chosen_group) break;
    }

    // Initialize the MediaCapture object settings
    wmc::MediaCaptureInitializationSettings init_settings {};
    init_settings.SourceGroup(chosen_group);
    init_settings.SharingMode(wmc::MediaCaptureSharingMode::SharedReadOnly);
    init_settings.MemoryPreference(wmc::MediaCaptureMemoryPreference::Cpu);
    init_settings.StreamingCaptureMode(wmc::StreamingCaptureMode::Video);

    capture_ = wmc::MediaCapture{};
    co_await capture_.InitializeAsync(init_settings);

    const auto source = capture_.FrameSources().Lookup(source_info_.Id());

    wmcf::MediaFrameFormat best_format { nullptr };
    int best_width = 0;
    int best_height = 0;
    long long best_size_delta = 0;
    float best_framerate = 0.0f;

    // Loop through available formats for this
    for (const auto available_formats = source.SupportedFormats(); auto const& format : available_formats)
    {
        // We only want YUV (NV12)
        if (format.Subtype() != wmmp::MediaEncodingSubtypes::Nv12()) continue;

        // Start querying information relevant to the frame
        auto vfmt = format.VideoFormat();
        if (!vfmt) continue;

        const auto this_width = vfmt.Width();
        const auto this_height = vfmt.Height();
        auto fr = format.FrameRate();
        const float this_fps = (fr.Denominator() != 0) ? static_cast<float>(fr.Numerator()) / static_cast<float>(fr.Denominator()) : 0.0;

        // Compute the frame delta
        const long long d_width = std::llabs(static_cast<long long>(ideal_width_) - static_cast<long long>(this_width));
        const long long d_height = std::llabs(static_cast<long long>(ideal_height_) - static_cast<long long>(this_height));
        const long long this_delta = d_width + d_height;

        // Do we have a best format?
        if (!best_format)
        {
            // If not, this is
            best_format = format;
            best_size_delta = this_delta;
            best_framerate = this_fps;
            best_width = this_width;
            best_height = this_height;
        }
        else
        {
            // Compare the previous best delta with this one
            if (this_delta < best_size_delta)
            {
                // If we beat it, we are the best format
                best_format = format;
                best_size_delta = this_delta;
                best_framerate = this_fps;
                best_width = this_width;
                best_height = this_height;
            } else if (this_delta == best_size_delta && this_fps > best_framerate)
            {
                // If we match it and exceed frame rate, we are the best format
                best_format = format;
                best_size_delta = this_delta;
                best_framerate = this_fps;
                best_width = this_width;
                best_height = this_height;
            }
        }
    }

    // Check that we did in fact get a format
    if (!best_format)
    {
        throw std::runtime_error("Could not get an NV12 format.");
    }

    // Set the format of the source
    try
    {
        co_await source.SetFormatAsync(best_format);
    } catch (...)
    {
        std::cout << "[HL2 INITIALIZE ERROR] Could not set the HoloLens camera format. Is someone else using the camera?" << std::endl;
        throw std::runtime_error("Could not set the HoloLens camera format.");
    }

    // Set the instance vars
    frame_width_ = best_width;
    frame_height_ = best_height;
    frame_rate_ = best_framerate;

    // Create our reader
    frame_reader_ = co_await capture_.CreateFrameReaderAsync(source, wmmp::MediaEncodingSubtypes::Nv12());
    // Holding a weak reference to this??? I am severely limited by my lack of knowledge in what I am doing - GH
    std::weak_ptr<HoloLens2VideoSource> weak = weak_from_this();
    frame_arrived_handler_ = frame_reader_.FrameArrived([weak](wmcf::MediaFrameReader const& sender, wmcf::MediaFrameArrivedEventArgs const&)
    {
        // Welcome to C++ hell, population you and me - GH
        static std::once_flag once;
        std::call_once(once, []
        {
            try
            {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
            }
            catch (winrt::hresult_error const& ex) {}
        });
        // Check if we can get ourselves and the frame and call the cb
        if (const auto self = weak.lock())
        {
            if (const auto f = sender.TryAcquireLatestFrame())
            {
                self->frame_callback(f);
            }
        }
    });

    // Allocations for OpenCV resources
    intrinsics_ = cv::Mat(3, 3, CV_32F);
    intrinsics_set_ = false;
    frames_[0] = cv::Mat(frame_height_, frame_width_, CV_8UC1);
    frames_[1] = cv::Mat(frame_height_, frame_width_, CV_8UC1);
    poses_[0] = cv::Mat(4, 4, CV_32F);
    poses_[1] = cv::Mat(4, 4, CV_32F);
    write_index_ = 0;
    read_index_ = 0;

    // Start the frame reader
    co_await frame_reader_.StartAsync();
}


// UWP/WinRT/COM craziness: WinRT interop to get a raw pointer from BitmapBuffer
struct __declspec(uuid("5B0D3235-4DBA-4D44-865E-8F1D0E4FD04D")) IMemoryBufferByteAccess : IUnknown
{
    virtual HRESULT __stdcall GetBuffer(uint8_t** value, uint32_t* capacity) = 0;
    virtual ~IMemoryBufferByteAccess() = default;
};

void scv::video::HoloLens2VideoSource::frame_callback(wmcf::MediaFrameReference frame)
{
    // Where am I writing to?
    cv::Mat& frame_buffer = frames_[write_index_];
    cv::Mat& pose = poses_[write_index_];
    long long& ts = tss_[write_index_];

    // Get the video frame and the associated software bitmap
    const auto vmf = frame.VideoMediaFrame();
    const auto sb = vmf.SoftwareBitmap();

    // Lock the bitmap for CPU copying
    const auto buffer = sb.LockBuffer(wgi::BitmapBufferAccessMode::Read);
    const auto reference = buffer.CreateReference();
    /*
     * Brief explanation of the chicanery we're doing here:
     * BitmapBuffer implements a COM interface called "IMemoryBufferReference".
     * However, WinRT doesn't give you a header for it (because you can't use pointers in C#).
     * So we basically import the COM interface manually by creating the above
     * struct and loading the reference as a COM pointer.
     *
     * The longer I do this, the more systems programming feels like it's held
     * together by a bunch of hacks... - GH
     *
     * That being said, we get the capacity and the raw pointer here.
     */
    winrt::com_ptr<IMemoryBufferByteAccess> mba;
    reference.as(mba);
    uint8_t* raw = nullptr;
    uint32_t cap = 0;
    // Oh, hey! You guys remember HRESULTs from the good old days, right? -GH
    winrt::check_hresult(mba->GetBuffer(&raw, &cap));
    // Get the description of the Y (luma) plane
    const auto plane_desc = buffer.GetPlaneDescription(0);
    const int width = plane_desc.Width;
    const int height = plane_desc.Height;
    const int stride = plane_desc.Stride;
    const size_t start_index = static_cast<size_t>(plane_desc.StartIndex);
    // Offset our raw pointer to the start
    const uint8_t* src = raw + start_index;
    // Memcpy it into the mat
    for (int i = 0; i < height; i++)
    {
        std::memcpy(frame_buffer.ptr(i), src + i * stride, width);
    }

    // Get the device coordinate frame and copy that
    winrt::Windows::Foundation::Numerics::float4x4 camera_to_world {};
    const wps::SpatialCoordinateSystem frame_cs = frame.CoordinateSystem();
    if (const auto m = frame_cs.TryGetTransformTo(unity_cs_))
    {
        camera_to_world = m.Value();
    } else
    {
        return;
    }
    {
        pose.at<float>(0, 0) = camera_to_world.m11;
        pose.at<float>(0, 1) = camera_to_world.m12;
        pose.at<float>(0, 2) = camera_to_world.m13;
        pose.at<float>(0, 3) = camera_to_world.m14;
        pose.at<float>(1, 0) = camera_to_world.m21;
        pose.at<float>(1, 1) = camera_to_world.m22;
        pose.at<float>(1, 2) = camera_to_world.m23;
        pose.at<float>(1, 3) = camera_to_world.m24;
        pose.at<float>(2, 0) = camera_to_world.m31;
        pose.at<float>(2, 1) = camera_to_world.m32;
        pose.at<float>(2, 2) = camera_to_world.m33;
        pose.at<float>(2, 3) = camera_to_world.m34;
        pose.at<float>(3, 0) = camera_to_world.m41;
        pose.at<float>(3, 1) = camera_to_world.m42;
        pose.at<float>(3, 2) = camera_to_world.m43;
        pose.at<float>(3, 3) = camera_to_world.m44;
    }

    // Copy the timestamp
    // Fun fact: Windows timestamps are from 1601. I'm sure Blackbeard is pleased his files are safe. Arg! - GH
    const winrt::Windows::Foundation::TimeSpan sys_time = frame.SystemRelativeTime().Value();
    const winrt::Windows::Perception::PerceptionTimestamp perception_ts = winrt::Windows::Perception::PerceptionTimestampHelper::FromSystemRelativeTargetTime(sys_time);
    const winrt::Windows::Foundation::DateTime abs_time = perception_ts.TargetTime();
    const int64_t ticks = abs_time.time_since_epoch().count();
    const int64_t unix_ticks = ticks - TICKS_BETWEEN_EPOCHS;
    ts = unix_ticks / 10000;

    // Check if I need to write intrinsics
    if (!intrinsics_set_)
    {
        const winrt::Windows::Media::Devices::Core::CameraIntrinsics intrinsics = vmf.CameraIntrinsics();
        const winrt::Windows::Foundation::Numerics::float2 principal_pt = intrinsics.PrincipalPoint();
        const winrt::Windows::Foundation::Numerics::float2 focal_length = intrinsics.FocalLength();

        // Copy the intrinsics in
        intrinsics_.at<float>(0, 0) = focal_length.x;
        intrinsics_.at<float>(0, 1) = 0;
        intrinsics_.at<float>(0, 2) = principal_pt.x;
        intrinsics_.at<float>(1, 0) = 0;
        intrinsics_.at<float>(1, 1) = focal_length.y;
        intrinsics_.at<float>(1, 2) = principal_pt.y;
        intrinsics_.at<float>(2, 0) = 0;
        intrinsics_.at<float>(2, 1) = 0;
        intrinsics_.at<float>(2, 2) = 1.0f;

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

std::shared_ptr<scv::DataPacket> scv::video::HoloLens2VideoSource::process(std::shared_ptr<scv::DataPacket> input)
{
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
    // HL2 (WMR) extrinsics are right-handed
    frame->coordinate_convention = CoordinateConvention::RIGHT_HANDED;

    read_index_ ^= 1;
    return frame;
}


#endif