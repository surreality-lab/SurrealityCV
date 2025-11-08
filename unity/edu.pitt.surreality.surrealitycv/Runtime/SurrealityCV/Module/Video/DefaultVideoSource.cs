using System;

namespace SurrealityCV.Module.Video
{
    #if UNITY_VISIONOS
    using PlatformVideoSource = VisionOSMainCameraSource;
    // #elif UNITY_UWP
    // using PlatformVideoSource = HoloLens2VideoSource;
    #else
    using PlatformVideoSource = OpenCvVideoSource;
    #endif
    
    public class DefaultVideoSource : PlatformVideoSource { }
}