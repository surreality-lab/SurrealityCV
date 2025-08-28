using System;
using UnityEngine;

namespace SurrealityCV.Module.Pose3D
{
    /// <summary>
    /// A module that draws poses from a previous module on the source_frame.
    /// </summary>
    public class DrawPoses : Module
    {
        [Serializable]

        private struct DrawPosesAllConfig
        {
            public float length;
            public int thickness;
        }

        private struct DrawPosesLengthConfig
        {
            public float length;
        }

        /// <summary>
        /// Create an DrawPoses module
        /// </summary>
        /// <param name="length"> </param>
        /// <param name="thickness"> </param>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public DrawPoses(float length, int thickness)
        {
            if (!Module.IsModuleAvailable("DrawPoses"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            DrawPosesAllConfig cfg;
            cfg.length = length;
            cfg.thickness = thickness;
            Create("DrawPoses", JsonUtility.ToJson(cfg));
        }

        public DrawPoses(float length)
        {
            if (!Module.IsModuleAvailable("DrawPoses"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            DrawPosesLengthConfig cfg;
            cfg.length = length;
            Create("DrawPoses", JsonUtility.ToJson(cfg));
        }

        public DrawPoses()
        {
            if (!Module.IsModuleAvailable("DrawPoses"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            Create("DrawPoses", JsonUtility.ToJson(""));
        }
    }
}