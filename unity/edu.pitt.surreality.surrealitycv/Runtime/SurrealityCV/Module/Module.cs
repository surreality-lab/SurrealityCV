using System;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace SurrealityCV.Module
{
    public abstract class Module : IDisposable
    {
        private static string[] _availableModules;
        private static readonly object AvailLock = new();
        
        public ModuleHandle handle;
        public string Name { get; private set; }

        /// <summary>
        /// Gets the list of available modules on the unmanaged side.
        /// </summary>
        /// <returns>The list of module names available for instantiation</returns>
        public static string[] GetAvailableModules()
        {
            var cached = _availableModules;
            if (cached != null) return cached;

            lock (AvailLock)
            {
                if (_availableModules != null) return _availableModules;

                int nModules = Interop.scv_get_num_available_modules();
                var arr = new string[nModules];
                for (int i = 0; i < nModules; i++)
                {
                    // Cool dynamic string length design pattern
                    // https://stackoverflow.com/questions/42180736/how-to-marshal-an-out-string-from-native-code
                    int len = 0;
                    if (!Interop.scv_get_module_name(i, null, ref len)) 
                        continue;
                    
                    var sb = new StringBuilder(len);
                    if (!Interop.scv_get_module_name(i, sb, ref len))
                        continue;
                    
                    arr[i] = sb.ToString();
                }
                _availableModules = arr;
                return arr;
            }
        }

        /// <summary>
        /// Checks whether a module is available on the unmanaged side.
        /// </summary>
        /// <param name="moduleName">The name of the module</param>
        /// <returns>true if the module is available, false otherwise</returns>
        protected static bool IsModuleAvailable(string moduleName)
        {
            foreach (var module in GetAvailableModules())
                if (string.Equals(moduleName, module, StringComparison.Ordinal))
                    return true;
            return false;
        }
        
        /// <summary>
        /// Creates a new module.
        /// </summary>
        /// <param name="name">The name of the module to create.</param>
        /// <param name="jsonConfig">The configuration for the module as JSON.</param>
        protected void Create(string name, string jsonConfig)
        {
            ThrowIfDisposed();
            if (handle is { IsInvalid: false })
                throw new InvalidOperationException("Module already exists.");
            
            if (string.IsNullOrEmpty(name))
                throw new ArgumentNullException(nameof(name));
            
            Name = name;
            
            uint raw = Interop.scv_create_module(name, jsonConfig);
            handle = new ModuleHandle(raw);
        }
        
        #region IDisposable Support

        private int disposed;
        public void Dispose()
        {
            if (Interlocked.Exchange(ref disposed, 1) != 0)
                return;
            
            handle?.Dispose();
            handle = null;
            
            Name = null;
            
            GC.SuppressFinalize(this);
        }

        private void ThrowIfDisposed()
        {
            if (disposed != 0) throw new ObjectDisposedException(GetType().Name);
        }
        
        #endregion
    }
}