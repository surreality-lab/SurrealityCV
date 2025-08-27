using System;
using System.Collections.Generic;
using System.Threading;

namespace SurrealityCV
{
    /// <summary>
    /// A computer vision pipeline made up of modules that each
    /// perform a discrete action.
    /// </summary>
    public class Pipeline : IDisposable
    {
        /// <summary>
        /// A pipeline error, or no error, with information about the error
        /// and the module that caused it.
        /// </summary>
        public sealed class PipelineError
        {
            public enum PipelineErrorType
            {
                NONE,
                INVALID_HANDLE,
                INITIALIZATION_ERROR,
                MODULE_ERROR
            }

            public PipelineErrorType ErrorType { get; private set; }
            public Module.Module ErroringModule { get; private set; }

            public PipelineError(Pipeline pl, int err)
            {
                switch (err)
                {
                    case -3:
                        ErrorType = PipelineErrorType.INVALID_HANDLE;
                        ErroringModule = null;
                        break;
                    case -2:
                        ErrorType = PipelineErrorType.INITIALIZATION_ERROR;
                        ErroringModule = null;
                        break;
                    case -1:
                        ErrorType = PipelineErrorType.NONE;
                        ErroringModule = null;
                        break;
                    default:
                        ErrorType = PipelineErrorType.MODULE_ERROR;
                        ErroringModule = (err >= 0 && err < pl.modules.Count) ? pl.modules[err] : null;
                        break;
                }
            }
        }

        private PipelineHandle handle;
        private readonly List<Module.Module> modules = new();
        
        /// <summary>
        /// Creates a new empty pipeline.
        /// </summary>
        public Pipeline()
        {
            uint raw = Interop.scv_create_pipeline();
            handle = new PipelineHandle(raw);
        }

        #region IDisposable Support

        private int disposed;

        public void Dispose()
        {
            if (Interlocked.Exchange(ref disposed, 1) != 0) return;

            handle?.Dispose();
            handle = null;
            
            modules.Clear();
            GC.SuppressFinalize(this);
        }
        
        private void ThrowIfDisposed()
        {
            if (disposed != 0) throw new ObjectDisposedException(nameof(Pipeline));
        }
        
        #endregion

        /// <summary>
        /// Adds a module to the pipeline.
        /// </summary>
        /// <param name="module">The module to add</param>
        /// <exception cref="Exception">There was an error adding the module to the pipeline</exception>
        public void AddModule(Module.Module module)
        {
            ThrowIfDisposed();
            if (module is null) throw new ArgumentNullException(nameof(module));
            
            if (!Interop.scv_add_module_to_pipeline(module.handle.UIntValue, handle.UIntValue)) 
                throw new Exception("Could not add module to pipeline. I/O type mismatch?");

            modules.Add(module);
        }

        /// <summary>
        /// Start the pipeline in a new thread.
        /// </summary>
        public void Start()
        {
            ThrowIfDisposed();
            Interop.scv_pipeline_async_start(handle.UIntValue);
        }

        /// <summary>
        /// Check if the pipeline is currently running.
        /// </summary>
        /// <returns>true if the pipeline is running, false otherwise</returns>
        public bool IsRunning()
        {
            ThrowIfDisposed();
            return Interop.scv_pipeline_async_is_running(handle.UIntValue);
        }

        /// <summary>
        /// Sends a stop signal to the pipeline thread.
        /// </summary>
        public void Stop()
        {
            ThrowIfDisposed();
            Interop.scv_pipeline_async_stop(handle.UIntValue);
        }

        /// <summary>
        /// Waits for the pipeline to finish execution. Call <see cref="Stop"/> first or this will block.
        /// </summary>
        public void Wait()
        {
            ThrowIfDisposed();
            Interop.scv_pipeline_async_wait(handle.UIntValue);
        }

        /// <summary>
        /// Gets the error status of the pipeline.
        /// </summary>
        /// <returns>A PipelineError with information about the error status of the pipeline</returns>
        public PipelineError GetErrorStatus()
        {
            ThrowIfDisposed();
            int code = Interop.scv_pipeline_async_error(handle.UIntValue);
            return new PipelineError(this, code);
        }
    }
}