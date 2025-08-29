using System;
using UnityEngine;

namespace SurrealityCV.Module.Video
{
    /// <summary>
    /// A VisionOS Main Camera Source module.
    /// </summary>
    public class VisionOSMainCameraSource : Module
    {
        //[Serializable]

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

            Create("VisionOSMainCameraSource", "");
        }
    }
}