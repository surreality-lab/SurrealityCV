using System;
using System.Text;

namespace SurrealityCV
{
    public abstract class Module
    {
        private static string[] availableModules;

        /// <summary>
        /// Gets the list of available modules on the unmanaged side.
        /// </summary>
        /// <returns>The list of module names available for instantiation</returns>
        public static string[] GetAvailableModules()
        {
            if (availableModules != null)
            {
                return availableModules;
            }
            // Get the number of modules
            int n_modules = Interop.scv_get_num_available_modules();
            availableModules = new string[n_modules];
            for (int i = 0; i < n_modules; i++)
            {
                // Cool dynamic string length design pattern
                // https://stackoverflow.com/questions/42180736/how-to-marshal-an-out-string-from-native-code
                int len = 0;
                if (!Interop.scv_get_module_name(i, null, ref len))
                {
                    continue;
                }
                StringBuilder sb = new(len);
                if (!Interop.scv_get_module_name(i, sb, ref len))
                {
                    continue;
                }
                availableModules[i] = sb.ToString();
            }
            return availableModules;
        }

        /// <summary>
        /// Checks whether a module is available on the unmanaged side.
        /// </summary>
        /// <param name="moduleName">The name of the module</param>
        /// <returns>true if the module is available, false otherwise</returns>
        public static bool IsModuleAvailable(string moduleName)
        {
            string[] modules = GetAvailableModules();
            foreach (string mod in modules)
            {
                if (mod.Equals(moduleName))
                {
                    return true;
                }
            }
            return false;
        }

        public Handle handle { get; private set; }
        public string name { get; private set; }

        /// <summary>
        /// Creates a new module.
        /// </summary>
        /// <param name="name">The name of the module to create.</param>
        /// <param name="jsonConfig">The configuration for the module as JSON.</param>
        public void Create(string name, string jsonConfig)
        {
            this.name = name;
            handle = new Handle(Interop.scv_create_module(name, jsonConfig));
        }

        ~Module()
        {
            if (handle != null)
            {
                Interop.scv_destroy_module(handle.rawHandle);   
            }
        }
    }
}