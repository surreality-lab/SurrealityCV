using System;

namespace SurrealityCV.Module.Video
{
    #if UNITY_VISIONOS
    using PlatformVideoSource = VisionOSMainCameraSource;
    #else
    using PlatformVideoSource = OpenCvVideoSource;
    #endif
    
    public class DefaultVideoSource : PlatformVideoSource { }
}