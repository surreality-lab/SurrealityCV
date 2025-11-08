using System;
using System.Diagnostics.CodeAnalysis;
using UnityEngine;

namespace SurrealityCV.Module.Video
{
    /// <summary>
    /// An OpenCV VideoCapture source module. Requires precalibration.
    /// </summary>
    public class OpenCvVideoSource : Module
    {
        [Serializable]
        [SuppressMessage("ReSharper", "InconsistentNaming")]
        private struct OpenCvVideoSourceConfig
        {
            public int camera_index;
            public float[] intrinsics;
            public float[] extrinsics;
            public float[] dist_coeffs;
        }

        /// <summary>
        /// Create a OpenCVVideoSource module. Will trigger a request for camera access on Mac.
        /// </summary>
        /// <param name="cameraIndex">The index of the VideoSource to open</param>
        /// <param name="instrinsics">The camera intrinsics matrix as a row-order 3x3 float array</param>
        /// <param name="extrinsics">The camera extrinsics matrix as a row-order 4x4 float array</param>
        /// <param name="distCoeffs">The distortion coefficients as a row-order float array</param>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        /// <exception cref="ArgumentException">Incorrectly formatted intrinsics or extrinsics</exception>
        public OpenCvVideoSource(int cameraIndex, float[] instrinsics, float[] extrinsics, float[] distCoeffs)
        {
            if (!Module.IsModuleAvailable("OpenCVVideoSource"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            if (instrinsics.Length != 9 || extrinsics.Length != 16)
            {
                throw new ArgumentException("Instrinsics must have length 9 and extrinsics must have length 16");
            }

            OpenCvVideoSourceConfig cfg;
            cfg.camera_index = cameraIndex;
            cfg.intrinsics = instrinsics;
            cfg.extrinsics = extrinsics;
            cfg.dist_coeffs = distCoeffs;
            Create("OpenCVVideoSource", JsonUtility.ToJson(cfg));
        }

        public OpenCvVideoSource()
        {
            if (!Module.IsModuleAvailable("OpenCVVideoSource"))
            {
                throw new NotImplementedException("Module unsupported");
            }
            Create("OpenCVVideoSource", "{}");
        }
    }
}