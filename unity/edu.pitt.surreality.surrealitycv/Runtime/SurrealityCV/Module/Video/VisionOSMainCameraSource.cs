using System;
using System.Diagnostics.CodeAnalysis;
using UnityEngine;

namespace SurrealityCV.Module.Video
{
    /// <summary>
    /// A VisionOS Main Camera Source module.
    /// </summary>
    public class VisionOSMainCameraSource : Module
    {
        [Serializable]
        [SuppressMessage("ReSharper", "InconsistentNaming")]
        private struct VisionOSMainCameraSourceConfig
        {
            public int width;
            public int height;
        }

        /// <summary>
        /// Create an VisionOSMainCameraSource module
        /// </summary>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public VisionOSMainCameraSource()
        {
            if (!Module.IsModuleAvailable("VisionOSMainCameraSource"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            Create("VisionOSMainCameraSource", "{}");
        }

        public VisionOSMainCameraSource(int idealWidth, int idealHeight)
        {
            if (!Module.IsModuleAvailable("VisionOSMainCameraSource"))
            {
                throw new NotImplementedException("Module unsupported");
            }
            
            VisionOSMainCameraSourceConfig config = new VisionOSMainCameraSourceConfig
            {
                width = idealWidth,
                height = idealHeight
            };

            Create("VisionOSMainCameraSource", JsonUtility.ToJson(config));
        }
    }
}