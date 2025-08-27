using System;
using System.Runtime.InteropServices;
using System.Threading;
using Microsoft.Win32.SafeHandles;

namespace SurrealityCV
{
    /// <summary>
    /// A buffer that is returned by a callback function containing multiple streams.
    /// Streams can have different data types (float, byte, or int) and are effectively 3D matrices.
    /// </summary>
    public sealed class Buffer : IDisposable
    {
        // Debug counter to verify proper disposal of buffers
        public static int BuffersAlive => _buffers;
        private static int _buffers = 0;
        
        /// <summary>
        /// Safe handle wrapper for unmanaged pointer to buffer.
        /// </summary>
        private sealed class BufferSafeHandle : SafeHandleZeroOrMinusOneIsInvalid
        {
            // Required by SafeHandle. ownsHandle=true => ReleaseHandle() will be called by the finalizer.
            public BufferSafeHandle() : base(ownsHandle: true)
            {
            }

            public BufferSafeHandle(IntPtr ptr) : base(ownsHandle: true)
            {
                SetHandle(ptr);
            }

            protected override bool ReleaseHandle()
            {
                // Free the buffer on the unmanaged side; assume it tolerates null/zero checks
                if (!IsInvalid)
                {
                    Interop.scv_buffer_free(handle);
                }

                // Nothing to set to zero; SafeHandle handles that
                return true;
            }
        }

        private BufferSafeHandle handle;
        private int? numStreams;
        private BufferStream[] streams;
        private bool disposed;

        /// <summary>
        /// A reference to a buffer delivered by a callback.
        /// </summary>
        /// <param name="bPtr">The unmanaged pointer associated with the buffer</param>
        public Buffer(IntPtr bPtr)
        {
            if (bPtr == IntPtr.Zero)
                throw new ArgumentException("Buffer pointer must not be null.", nameof(bPtr));

            handle = new BufferSafeHandle(bPtr);
            Interlocked.Increment(ref _buffers);
        }

        /// <summary>
        /// Dispose pattern to release unmanaged buffer.
        /// </summary>
        public void Dispose()
        {
            if (disposed) return;
            disposed = true;

            // Dispose the SafeHandle (idempotent). This will ultimately call scv_buffer_free.
            handle?.Dispose();
            handle = null;

            // Help GC break object graphs
            streams = null;
            numStreams = null;

            Interlocked.Decrement(ref _buffers);
            GC.SuppressFinalize(this); // no finalizer, but consistent
        }

        /// <summary>
        /// Throws an exception if the buffer has already been disposed. Useful for buffer getters.
        /// </summary>
        /// <exception cref="ObjectDisposedException">Buffer has already been disposed.</exception>
        private void ThrowIfDisposed()
        {
            if (disposed) throw new ObjectDisposedException(nameof(Buffer));
        }

        /// <summary>
        /// Returns the number of streams in the buffer.
        /// </summary>
        public int GetNumStreams()
        {
            ThrowIfDisposed();

            if (numStreams.HasValue) return numStreams.Value;

            int n = Interop.scv_buffer_get_n_streams(handle.DangerousGetHandle());
            if (n < 0)
                throw new InvalidOperationException("Unmanaged buffer reported a negative number of streams.");

            numStreams = n;
            // Pre-create stream objects once to avoid repeated allocations later.
            streams = new BufferStream[n];
            for (int i = 0; i < n; i++)
            {
                streams[i] = new BufferStream(this, i);
            }

            return n;
        }

        /// <summary>
        /// Get a stream from the buffer.
        /// </summary>
        /// <param name="index">The index of the stream</param>
        /// <returns>A `BufferStream` representing a reference to the stream, or null if out of range.</returns>
        public BufferStream GetStream(int index)
        {
            ThrowIfDisposed();

            int n = GetNumStreams();
            if (index < 0 || index >= n) return null;
            // Preallocated in GetNumStreams()
            return streams[index];
        }

        /// <summary>
        /// Internal accessor for native pointer. Caller must have validated non-disposed state.
        /// </summary>
        private IntPtr NativePtr
        {
            get
            {
                ThrowIfDisposed();
                return handle.DangerousGetHandle();
            }
        }

        /// <summary>
        /// A reference to a stream within a buffer. Essentially a wrapper around a matrix.
        /// Unfortunately, typing and data access must be managed by the user.
        /// Generally, OpenCV matrices with multiple channels (depth > 1) are interlaced (C1 C2 C3 C1...)
        /// </summary>
        public sealed class BufferStream
        {
            private readonly Buffer buffer;
            private int Index { get; }

            private Interop.BufferStreamType? bufferStreamType;
            private int? width;
            private int? height;
            private int? depth;

            private float[] floatData;
            private int[] intData;
            private byte[] byteData;

            internal BufferStream(Buffer buffer, int index)
            {
                this.buffer = buffer ?? throw new ArgumentNullException(nameof(buffer));
                this.Index = index;
            }

            /// <summary>
            /// Gets the type of this stream.
            /// </summary>
            private Interop.BufferStreamType GetStreamType()
            {
                buffer.ThrowIfDisposed();

                if (bufferStreamType.HasValue) return bufferStreamType.Value;
                bufferStreamType = Interop.scv_buffer_get_stream_type(buffer.NativePtr, Index);
                return bufferStreamType.Value;
            }

            /// <summary>Gets the width of this stream.</summary>
            public int GetWidth()
            {
                buffer.ThrowIfDisposed();

                if (width.HasValue) return width.Value;
                width = Interop.scv_buffer_get_stream_width(buffer.NativePtr, Index);
                return width.Value;
            }

            /// <summary>Gets the height of this stream.</summary>
            public int GetHeight()
            {
                buffer.ThrowIfDisposed();

                if (height.HasValue) return height.Value;
                height = Interop.scv_buffer_get_stream_height(buffer.NativePtr, Index);
                return height.Value;
            }

            /// <summary>Gets the depth (channels) of this stream.</summary>
            public int GetDepth()
            {
                buffer.ThrowIfDisposed();

                if (depth.HasValue) return depth.Value;
                depth = Interop.scv_buffer_get_stream_depth(buffer.NativePtr, Index);
                return depth.Value;
            }

            /// <summary>
            /// Gets the data of the stream as a float array. (Copies data.)
            /// </summary>
            public float[] GetFloatData()
            {
                buffer.ThrowIfDisposed();

                if (GetStreamType() != Interop.BufferStreamType.FLOAT)
                    throw new InvalidCastException("Buffer stream is not a float matrix.");

                if (floatData != null) return floatData;

                int count = GetWidth() * GetHeight() * GetDepth();
                floatData = new float[count];
                IntPtr dPtr = Interop.scv_buffer_get_stream_data_ptr(buffer.NativePtr, Index);
                Marshal.Copy(dPtr, floatData, 0, count);
                return floatData;
            }

            /// <summary>
            /// Gets the data of the stream as an int array. (Copies data.)
            /// </summary>
            public int[] GetIntData()
            {
                buffer.ThrowIfDisposed();

                if (GetStreamType() != Interop.BufferStreamType.INT)
                    throw new InvalidCastException("Buffer stream is not an int matrix.");

                if (intData != null) return intData;

                int count = GetWidth() * GetHeight() * GetDepth();
                intData = new int[count];
                IntPtr dPtr = Interop.scv_buffer_get_stream_data_ptr(buffer.NativePtr, Index);
                Marshal.Copy(dPtr, intData, 0, count);
                return intData;
            }

            /// <summary>
            /// Gets the data of the stream as a byte array. (Copies data.)
            /// </summary>
            public byte[] GetByteData()
            {
                buffer.ThrowIfDisposed();

                if (GetStreamType() != Interop.BufferStreamType.BYTE)
                    throw new InvalidCastException("Buffer stream is not a byte matrix.");

                if (byteData != null) return byteData;

                int count = GetWidth() * GetHeight() * GetDepth();
                byteData = new byte[count];
                IntPtr dPtr = Interop.scv_buffer_get_stream_data_ptr(buffer.NativePtr, Index);
                Marshal.Copy(dPtr, byteData, 0, count);
                return byteData;
            }
        }
    }
}