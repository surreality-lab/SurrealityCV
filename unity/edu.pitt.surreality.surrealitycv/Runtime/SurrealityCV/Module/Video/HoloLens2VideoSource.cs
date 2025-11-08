// This feature is currently broken. We're working to fix it, but it doesn't quite work yet.
/*
using System;
using System.Diagnostics.CodeAnalysis;
using Microsoft.MixedReality.OpenXR;
using System.Runtime.InteropServices;
using UnityEngine;

namespace SurrealityCV.Module.Video
{
    /// <summary>
    /// A VisionOS Main Camera Source module.
    /// </summary>
    public class HoloLens2VideoSource : Module
    {
        [Serializable]
        private struct HoloLens2VideoSourceConfig
        {
            public ulong spatial_coordinate_system;
            public int width;
            public int height;
        }

        /// <summary>
        /// Create an HoloLens2VideoSource module
        /// </summary>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public HoloLens2VideoSource()
        {
            if (!Module.IsModuleAvailable("HoloLens2VideoSource"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            HoloLens2VideoSource cfg = new HoloLens2VideoSource();
            cfg.width = int.MaxValue;
            cfg.height = int.MaxValue;
            
            // Here we go, get the coordinate system
            SpatialCoordinateSystem cs = PerceptionInterop.GetSceneCoordinateSystem(Pose.identity) as SpatialCoordinateSystem;
            // Convert to IUnknown
            IntPtr pUnk = Marshal.GetIUnknownForObject(cs);
            cfg.spatial_coordinate_system = (ulong)pUnk.ToInt64();


            Create("HoloLens2VideoSource", JsonUtility.ToJson(cfg));
        }
    }
}
*/