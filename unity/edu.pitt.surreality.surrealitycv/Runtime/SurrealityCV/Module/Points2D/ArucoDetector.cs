using System;
using UnityEngine;

namespace SurrealityCV.Module.Points2D
{
    /// <summary>
    /// A basic ArUco marker detector module that finds 2D positions of ArUco
    /// marker corners from a predefined dictionary.
    /// </summary>
    public class ArucoDetector : Module
    {
        [Serializable]

        //WIP: Griffin adding more options to the .cpp file
        private struct ArucoDetectorConfig
        {
            public int dictionary_type;
        }

        /// <summary>
        /// Create an Aruco Detector module
        /// </summary>
        /// <param name="dictionary_type">The id of the dictionary to use</param>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public ArucoDetector(int dictionary_type)
        {
            if (!Module.IsModuleAvailable("ArucoDetector"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            ArucoDetectorConfig cfg;
            cfg.dictionary_type = dictionary_type;
            Create("ArucoDetector", JsonUtility.ToJson(cfg));
        }
    }
}
