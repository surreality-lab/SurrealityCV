using System;
using System.Collections.Generic;

namespace SurrealityCV
{
    /// <summary>
    /// A computer vision pipeline made up of modules that each
    /// perform a discrete action.
    /// </summary>
    public class Pipeline
    {
        /// <summary>
        /// A pipeline error, or no error, with information about the error
        /// and the module that caused it.
        /// </summary>
        public class PipelineError
        {
            public enum PipelineErrorType
            {
                NONE,
                INVALID_HANDLE,
                INITIALIZATION_ERROR,
                MODULE_ERROR
            }

            public PipelineErrorType errorType { get; private set; }
            public Module erroringModule { get; private set; }

            public PipelineError(Pipeline pl, int err)
            {
                switch (err)
                {
                    case -3:
                        errorType = PipelineErrorType.INVALID_HANDLE;
                        erroringModule = null;
                        break;
                    case -2:
                        errorType = PipelineErrorType.INITIALIZATION_ERROR;
                        erroringModule = null;
                        break;
                    case -1:
                        errorType = PipelineErrorType.NONE;
                        erroringModule = null;
                        break;
                    default:
                        errorType = PipelineErrorType.MODULE_ERROR;
                        erroringModule = pl.modules[err];
                        break;
                }
            }
        }

        public readonly Handle handle;
        public List<Module> modules { get; private set; }

        /// <summary>
        /// Creates a new empty pipeline.
        /// </summary>
        /// <exception cref="Exception">There was an error creating the pipeline.</exception>
        public Pipeline()
        {
            handle = new Handle(Interop.scv_create_pipeline());
            if (handle.GetError().HasValue)
            {
                throw new Exception("Error creating pipeline: " + handle.GetError().Value.ToString());
            }
            modules = new();
        }

        ~Pipeline()
        {
            if (handle != null)
            {
                Interop.scv_destroy_pipeline(handle.rawHandle);
            }
        }

        /// <summary>
        /// Adds a module to the pipeline.
        /// </summary>
        /// <param name="module">The module to add</param>
        /// <exception cref="Exception">There was an error adding the module to the pipeline</exception>
        public void AddModule(Module module)
        {
            if (!Interop.scv_add_module_to_pipeline(module.handle.rawHandle, handle.rawHandle))
            {
                throw new Exception("Could not add module to pipeline. I/O type mismatch?");
            }
            modules.Add(module);
        }

        /// <summary>
        /// Start the pipeline in a new thread.
        /// </summary>
        public void Start()
        {
            Interop.scv_pipeline_async_start(handle.rawHandle);
        }

        /// <summary>
        /// Check if the pipeline is currently running.
        /// </summary>
        /// <returns>true if the pipeline is running, false otherwise</returns>
        public bool IsRunning()
        {
            return Interop.scv_pipeline_async_is_running(handle.rawHandle);
        }

        /// <summary>
        /// Sends a stop signal to the pipeline thread.
        /// </summary>
        public void Stop()
        {
            Interop.scv_pipeline_async_stop(handle.rawHandle);
        }

        /// <summary>
        /// Waits for the pipeline to finish execution. Make sure
        /// to call `Stop()` before this function, otherwise the main
        /// thread will block!
        /// </summary>
        public void Wait()
        {
            Interop.scv_pipeline_async_wait(handle.rawHandle);
        }

        /// <summary>
        /// Gets the error status of the pipeline.
        /// </summary>
        /// <returns>A PipelineError with information about the error status of the pipeline</returns>
        public PipelineError GetErrorStatus()
        {
            return new PipelineError(this, Interop.scv_pipeline_async_error(handle.rawHandle));
        }
    }
}