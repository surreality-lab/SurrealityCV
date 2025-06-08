
using System;
using System.Runtime.InteropServices;

namespace SurrealityCV
{
    /// <summary>
    /// A buffer that is returned by a callback function containing multiple streams.
    /// Streams can have different data types (float, byte, or int) and are effectively 3D matrices.
    /// </summary>
    public class Buffer
    {
        /// <summary>
        /// A reference to a stream within a buffer. Essentially a wrapper around a matrix.
        /// Unfortunately, typing and data access must be managed by the user.
        /// Generally, OpenCV matrices with multiple channels (depth > 1) are interlaced (C1 C2 C3 C1...)
        /// </summary>
        public class BufferStream
        {
            public Buffer buffer { get; private set; }
            public int index { get; private set; }
            private Interop.BufferStreamType? bufferStreamType;
            private int? width;
            private int? height;
            private int? depth;

            private float[] floatData;
            private int[] intData;
            private byte[] byteData;

            /// <summary>
            /// Create a new buffer stream reference.
            /// </summary>
            /// <param name="buffer">The buffer object to which this stream belongs</param>
            /// <param name="index"></param>
            public BufferStream(Buffer buffer, int index)
            {
                this.buffer = buffer;
                this.index = index;
            }

            /// <summary>
            /// Gets the type of this stream.
            /// </summary>
            /// <returns>The type of this stream.</returns>
            public Interop.BufferStreamType GetStreamType()
            {
                if (bufferStreamType.HasValue)
                {
                    return bufferStreamType.Value;
                }
                else
                {
                    bufferStreamType = Interop.scv_buffer_get_stream_type(buffer.bPtr, index);
                    return bufferStreamType.Value;
                }
            }

            /// <summary>
            /// Gets the width of this stream.
            /// </summary>
            /// <returns>The width of the stream.</returns>
            public int GetWidth()
            {
                if (width.HasValue)
                {
                    return width.Value;
                }

                width = Interop.scv_buffer_get_stream_width(buffer.bPtr, index);
                return width.Value;
            }

            /// <summary>
            /// Gets the height of this stream.
            /// </summary>
            /// <returns>The height of the stream.</returns>
            public int GetHeight()
            {
                if (height.HasValue)
                {
                    return height.Value;
                }

                height = Interop.scv_buffer_get_stream_height(buffer.bPtr, index);
                return height.Value;
            }

            /// <summary>
            /// Gets the depth of this stream.
            /// </summary>
            /// <returns>The depth of this stream.</returns>
            public int GetDepth()
            {
                if (depth.HasValue)
                {
                    return depth.Value;
                }

                depth = Interop.scv_buffer_get_stream_depth(buffer.bPtr, index);
                return depth.Value;
            }

            /// <summary>
            /// Gets the data of the stream as a float array. Copy happens here!
            /// </summary>
            /// <returns>The stream data as an array of floats.</returns>
            /// <exception cref="InvalidCastException">If the stream is not a float stream</exception>
            public float[] GetFloatData()
            {
                if (GetStreamType() != Interop.BufferStreamType.FLOAT)
                {
                    throw new InvalidCastException("Buffer stream is not a float matrix.");
                }
                if (floatData != null)
                {
                    return floatData;
                }

                floatData = new float[GetWidth() * GetHeight() * GetDepth()];
                IntPtr dPtr = Interop.scv_buffer_get_stream_data_ptr(buffer.bPtr, index);
                Marshal.Copy(dPtr, floatData, 0, GetWidth() * GetHeight() * GetDepth());
                return floatData;
            }

            /// <summary>
            /// Gets the data of the stream as an int array. Copy happens here!
            /// </summary>
            /// <returns>The stream data as an array of ints.</returns>
            /// <exception cref="InvalidCastException">If the stream is not an int stream</exception>
            public int[] GetIntData()
            {
                if (GetStreamType() != Interop.BufferStreamType.INT)
                {
                    throw new InvalidCastException("Buffer stream is not an int matrix.");
                }
                if (intData != null)
                {
                    return intData;
                }

                intData = new int[GetWidth() * GetHeight() * GetDepth()];
                IntPtr dPtr = Interop.scv_buffer_get_stream_data_ptr(buffer.bPtr, index);
                Marshal.Copy(dPtr, intData, 0, GetWidth() * GetHeight() * GetDepth());
                return intData;
            }

            /// <summary>
            /// Gets the data of the stream as a byte array. Copy happens here!
            /// </summary>
            /// <returns>The stream data as an array of bytes.</returns>
            /// <exception cref="InvalidCastException">If the stream is not a byte stream</exception>
            public byte[] GetByteData()
            {
                if (GetStreamType() != Interop.BufferStreamType.BYTE)
                {
                    throw new InvalidCastException("Buffer stream is not a byte matrix.");
                }
                if (byteData != null)
                {
                    return byteData;
                }

                byteData = new byte[GetWidth() * GetHeight() * GetDepth()];
                IntPtr dPtr = Interop.scv_buffer_get_stream_data_ptr(buffer.bPtr, index);
                Marshal.Copy(dPtr, byteData, 0, GetWidth() * GetHeight() * GetDepth());
                return byteData;
            }
        }

        private IntPtr bPtr;
        private int? numStreams;
        private BufferStream[] streams;

        /// <summary>
        /// A reference to a buffer delivered by a callback.
        /// </summary>
        /// <param name="bPtr">The unmanaged pointer associated with the buffer</param>
        public Buffer(IntPtr bPtr)
        {
            // Set the pointer
            this.bPtr = bPtr;
        }

        ~Buffer()
        {
            // Free the buffer on the unmanaged side
            Interop.scv_buffer_free(bPtr);
        }

        /// <summary>
        /// Returns the number of streams in the buffer.
        /// </summary>
        /// <returns>The number of streams in the buffer</returns>
        public int GetNumStreams()
        {
            if (numStreams.HasValue)
            {
                return numStreams.Value;
            }

            numStreams = Interop.scv_buffer_get_n_streams(bPtr);
            streams = new BufferStream[numStreams.Value];
            return numStreams.Value;
        }

        /// <summary>
        /// Get a stream from the buffer.
        /// </summary>
        /// <param name="index">The index of the stream</param>
        /// <returns>A `BufferStream` representing a reference to the stream.</returns>
        public BufferStream GetStream(int index)
        {
            if (index < 0 || index >= GetNumStreams())
            {
                return null;
            }

            if (streams[index] != null)
            {
                return streams[index];
            }

            streams[index] = new BufferStream(this, index);
            return streams[index];
        }
    }
}
