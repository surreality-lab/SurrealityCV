using System;
using UnityEngine;

namespace SurrealityCV.Module.Points2D
{
    /// <summary>
    /// A module that draws detected ArUco markers from a previous module on
    /// the source_frame.
    /// </summary>
    public class DrawArucoMarkers : Module
    {
        //[Serializable]

        /// <summary>
        /// Create an Aruco Detector module
        /// </summary>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public DrawArucoMarkers()
        {
            if (!Module.IsModuleAvailable("DrawArucoMarkers"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            Create("DrawArucoMarkers", "");
        }
    }
}
