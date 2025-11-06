using System;
using System.Collections.Concurrent;
using UnityEngine;

namespace SurrealityCV.Util
{
    [DefaultExecutionOrder(-10000)]
    public class Dispatcher : MonoBehaviour
    {
        private static Dispatcher _instance;
        readonly ConcurrentQueue<Action> _queue = new ConcurrentQueue<Action>();

        /// <summary>
        /// Returns the instance of the dispatcher if it exists or instantiate the dispatcher. 
        /// </summary>
        static Dispatcher Instance
        {
            get
            {
                // If we don't have an existing dispatcher
                if (_instance is not null)
                {
                    return _instance;
                }
                // Create the dispatcher
                var obj = new GameObject("SurrealityCV_Dispatcher");
                _instance = obj.AddComponent<Dispatcher>();
                // Make it persist across scenes
                DontDestroyOnLoad(obj);
                return _instance;
            }
        }

        private void Awake()
        {
            // Singleton safety check
            if (_instance != null && _instance != this)
            {
                Destroy(this.gameObject);
                return;
            }
            _instance = this;
            DontDestroyOnLoad(gameObject);
        }

        /// <summary>
        /// Set an action to be run on the main thread.
        /// </summary>
        /// <param name="action">The action to run on the main thread.</param>
        public static void Enqueue(Action action)
        {
            if (action == null) return;
            Instance._queue.Enqueue(action);
        }

        void Update()
        {
            while (_queue.TryDequeue(out Action action))
            {
                try { action(); }
                catch (Exception e) { Debug.LogException(e); }
            }
        }
    }
}