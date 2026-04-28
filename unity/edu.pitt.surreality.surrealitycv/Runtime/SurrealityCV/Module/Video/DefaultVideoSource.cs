namespace SurrealityCV.Module.Video
{
    #if UNITY_VISIONOS
    using PlatformVideoSource = VisionOSMainCameraSource;
    #elif WINDOWS_UWP && SCV_HOLOLENS_AVAILABLE
    using PlatformVideoSource = HoloLens2VideoSource;
    #else
    using PlatformVideoSource = OpenCvVideoSource;
    #endif

    public class DefaultVideoSource : PlatformVideoSource { }
}
