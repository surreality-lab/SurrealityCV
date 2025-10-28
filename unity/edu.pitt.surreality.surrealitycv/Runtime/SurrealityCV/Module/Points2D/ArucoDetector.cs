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
        public enum DictionaryType
        {
            DICT_4X4_50 = 0,
            DICT_4X4_100,
            DICT_4X4_250,
            DICT_4X4_1000,
            DICT_5X5_50,
            DICT_5X5_100,
            DICT_5X5_250,
            DICT_5X5_1000,
            DICT_6X6_50,
            DICT_6X6_100,
            DICT_6X6_250,
            DICT_6X6_1000,
            DICT_7X7_50,
            DICT_7X7_100,
            DICT_7X7_250,
            DICT_7X7_1000,
            DICT_ARUCO_ORIGINAL,
            DICT_APRILTAG_16h5,
            DICT_APRILTAG_25h9,
            DICT_APRILTAG_36h10,
            DICT_APRILTAG_36h11,
            DICT_ARUCO_MIP_36h12
        }
        
        [Serializable]

        //WIP: Griffin adding more options to the .cpp file
        private struct ArucoDetectorConfig
        {
            public int dictionary_type;
        }

        /// <summary>
        /// Create an Aruco Detector module
        /// </summary>
        /// <param name="dictionaryType">The id of the dictionary to use</param>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public ArucoDetector(int dictionaryType)
        {
            if (!Module.IsModuleAvailable("ArucoDetector"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            ArucoDetectorConfig cfg;
            cfg.dictionary_type = dictionaryType;
            Create("ArucoDetector", JsonUtility.ToJson(cfg));
        }

        public ArucoDetector(DictionaryType dictionaryType) : this((int)dictionaryType) { }
    }
}
