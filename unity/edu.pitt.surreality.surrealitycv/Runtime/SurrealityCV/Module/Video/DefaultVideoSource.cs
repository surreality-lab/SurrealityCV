namespace SurrealityCV.Module.Video
{
    #if UNITY_VISIONOS
    using PlatformVideoSource = VisionOSMainCameraSource;
    #elif WINDOWS_UWP && SCV_HOLOLENS_AVAILABLE
    using PlatformVideoSource = HoloLens2VideoSource;
    #elif UNITY_ANDROID && !UNITY_EDITOR && SCV_OPENXR_AVAILABLE && SCV_QUEST_PASSTHROUGH_AVAILABLE
    using PlatformVideoSource = QuestVideoSource;
    #else
    using PlatformVideoSource = OpenCvVideoSource;
    #endif

    public class DefaultVideoSource : PlatformVideoSource { }
}
