using System;
using UnityEngine;

namespace SurrealityCV.Module.Video
{
    /// <summary>
    /// Dead simple wrapper modules that extract the source frame from
    /// scv::Points2D, scv::Points3D, and scv::Poses3D
    /// </summary>
    public class FrameExtractorPoints2D : Module
    {
        /// <summary>
        /// Create an FrameExtractorPoints2D module
        /// </summary>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public FrameExtractorPoints2D()
        {
            if (!Module.IsModuleAvailable("FrameExtractorPoints2D"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            Create("FrameExtractorPoints2D", "");
        }
    }

    public class FrameExtractorPoints3D : Module
    {
        /// <summary>
        /// Create an FrameExtractorPoints3D module
        /// </summary>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public FrameExtractorPoints3D()
        {
            if (!Module.IsModuleAvailable("FrameExtractorPoints3D"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            Create("FrameExtractorPoints3D", "");
        }
    }

    public class FrameExtractorPoses3D : Module
    {
        /// <summary>
        /// Create an FrameExtractorPoses3D module
        /// </summary>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public FrameExtractorPoses3D()
        {
            if (!Module.IsModuleAvailable("FrameExtractorPoses3D"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            Create("FrameExtractorPoses3D", "");
        }
    }
}