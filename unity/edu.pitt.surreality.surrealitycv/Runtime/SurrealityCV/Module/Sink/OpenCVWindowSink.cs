using System;
using UnityEngine;

namespace SurrealityCV.Module.Sink
{
    /// <summary>
    /// A video sink that opens an OpenCV window and shows each frame.
    /// </summary>
    public class OpenCvWindowSink : Module
    {
        //[Serializable]

        /// <summary>
        /// Create an OpenCvWindowSink module
        /// </summary>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public OpenCvWindowSink()
        {
            if (!Module.IsModuleAvailable("OpenCVWindowSink"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            Create("OpenCVWindowSink", "");
        }
    }
}