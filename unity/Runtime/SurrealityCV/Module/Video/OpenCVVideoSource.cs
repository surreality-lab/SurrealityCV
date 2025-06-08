using System;
using UnityEngine;

namespace SurrealityCV.Modules.Video
{
    /// <summary>
    /// An OpenCV VideoCapture source module. Requires precalibration.
    /// </summary>
    public class OpenCVVideoSource : Module
    {
        [Serializable]
        private struct OpenCVVideoSourceConfig
        {
            public int camera_index;
            public float[] intrinsics;
            public float[] extrinsics;
        }

        /// <summary>
        /// Create a OpenCVVideoSource module. Will trigger a request for camera access on Mac.
        /// </summary>
        /// <param name="camera_index">The index of the VideoSource to open</param>
        /// <param name="instrinsics">The camera intrinsics matrix as a row-order 3x3 float array</param>
        /// <param name="extrinsics">The camera extrinsics matrix as a row-order 4x4 float array</param>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        /// <exception cref="ArgumentException">Incorrectly formatted intrinsics or extrinsics</exception>
        public OpenCVVideoSource(int camera_index, float[] instrinsics, float[] extrinsics)
        {
            if (!Module.IsModuleAvailable("OpenCVVideoSource"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            if (instrinsics.Length != 9 || extrinsics.Length != 16)
            {
                throw new ArgumentException("Instrinsics must have length 9 and extrinsics must have length 16");
            }

            OpenCVVideoSourceConfig cfg;
            cfg.camera_index = camera_index;
            cfg.intrinsics = instrinsics;
            cfg.extrinsics = extrinsics;
            Create("OpenCVVideoSource", JsonUtility.ToJson(cfg));
        }
    }
}