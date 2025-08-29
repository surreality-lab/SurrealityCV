using System;
using UnityEngine;

namespace SurrealityCV.Module.Pose3D
{
    /// <summary>
    /// Basic planar marker PnP solve with IPPE. Markers must come with standard
    /// index * 4 labels. 3D translations and rotations are provided in index * 2
    /// notation (translation then rotation as Rodrigues vector).
    /// </summary>
    public class EzMarkerSolve : Module
    {
        [Serializable]

        private struct EzMarkerSolveConfig
        {
            public float marker_size;
        }

        /// <summary>
        /// Create an EZMarkerSolve module
        /// </summary>
        /// <param name="marker_size">Size of a given marker</param>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public EzMarkerSolve(float marker_size)
        {
            if (!Module.IsModuleAvailable("EZMarkerSolve"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            EzMarkerSolveConfig cfg;
            cfg.marker_size = marker_size;
            Create("EZMarkerSolve", JsonUtility.ToJson(cfg));
        }
    }
}