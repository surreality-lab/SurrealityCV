using System;
using UnityEngine;

namespace SurrealityCV.Module.Sink
{
    /// <summary>
    /// A basic debug sink that prints information about the received frame.
    /// </summary>
    public class DebugFrameSink : Module
    {
        //[Serializable]

        /// <summary>
        /// Create an DebugFrameSink module
        /// </summary>
        /// <exception cref="NotImplementedException">Module not supported</exception>
        public DebugFrameSink()
        {
            if (!Module.IsModuleAvailable("DebugFrameSink"))
            {
                throw new NotImplementedException("Module unsupported");
            }

            Create("DebugFrameSink", "");
        }
    }
}