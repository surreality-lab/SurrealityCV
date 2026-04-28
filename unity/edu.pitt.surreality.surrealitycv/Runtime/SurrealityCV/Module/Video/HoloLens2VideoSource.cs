// Compiled only on a UWP/HoloLens 2 player build that also has the
// Mixed Reality OpenXR plugin (com.microsoft.mixedreality.openxr) installed.
// SCV_HOLOLENS_AVAILABLE is set by a versionDefine on SurrealityCV.Runtime.asmdef.
#if WINDOWS_UWP && SCV_HOLOLENS_AVAILABLE
using System;
using System.Diagnostics.CodeAnalysis;
using System.Runtime.InteropServices;
using Microsoft.MixedReality.OpenXR;
using UnityEngine;
using Windows.Perception.Spatial;

namespace SurrealityCV.Module.Video
{
    /// <summary>
    /// A HoloLens 2 video source module. Captures NV12 frames from the
    /// front-facing PV camera and reports each frame's pose in Unity's
    /// scene coordinate system.
    /// </summary>
    public class HoloLens2VideoSource : Module
    {
        [Serializable]
        [SuppressMessage("ReSharper", "InconsistentNaming")]
        private struct HoloLens2VideoSourceConfig
        {
            public int width;
            public int height;
            // Signed because Unity's JsonUtility has spotty support for ulong
            // across versions; native reinterprets the bit pattern as IUnknown*.
            public long spatial_coordinate_system;
        }

        /// <summary>
        /// Create a HoloLens2VideoSource module at the highest available resolution.
        /// </summary>
        /// <exception cref="NotImplementedException">Native module not available.</exception>
        public HoloLens2VideoSource() : this(int.MaxValue, int.MaxValue) { }

        /// <summary>
        /// Create a HoloLens2VideoSource module, asking the camera for the format
        /// closest to the supplied dimensions.
        /// </summary>
        /// <param name="idealWidth">Desired frame width in pixels.</param>
        /// <param name="idealHeight">Desired frame height in pixels.</param>
        /// <exception cref="NotImplementedException">Native module not available.</exception>
        public HoloLens2VideoSource(int idealWidth, int idealHeight)
        {
            if (!Module.IsModuleAvailable("HoloLens2VideoSource"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            HoloLens2VideoSourceConfig cfg = new HoloLens2VideoSourceConfig
            {
                width = idealWidth,
                height = idealHeight,
                spatial_coordinate_system = 0L,
            };

            // Forward Unity's scene coordinate system to native so the per-frame
            // pose is reported in Unity's world. GetIUnknownForObject AddRefs the
            // returned IUnknown; native takes ownership of that +1 via com_ptr::attach.
            SpatialCoordinateSystem cs =
                PerceptionInterop.GetSceneCoordinateSystem(Pose.identity) as SpatialCoordinateSystem;
            if (cs != null)
            {
                IntPtr pUnk = Marshal.GetIUnknownForObject(cs);
                cfg.spatial_coordinate_system = pUnk.ToInt64();
            }

            Create("HoloLens2VideoSource", JsonUtility.ToJson(cfg));
        }
    }
}
#endif
