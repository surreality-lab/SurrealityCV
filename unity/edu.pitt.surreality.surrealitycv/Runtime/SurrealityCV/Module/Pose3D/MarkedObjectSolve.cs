using System;
using System.Collections.Generic;
using UnityEngine;

namespace SurrealityCV.Module.Pose3D
{
    public class MarkedObjectSolve : Module
    {
        public enum SolveMethod
        {
            Iterative,
            EPnP
        }
        
        [Serializable]
        private struct SerializablePoint
        {
            public float x, y, z;

            public SerializablePoint(Vector3 point)
            {
                x = point.x;
                y = point.y;
                z = point.z;
            } 
            
            public Vector3 Point => new Vector3(x, y, z);
        }

        [Serializable]
        private struct MarkedObjectConfig
        {
            public List<SerializablePoint> points;
            public List<int> marker_ids;
        }

        [Serializable]
        private struct MarkedObjectSolveConfig
        {
            public List<MarkedObjectConfig> objects;
            public string method;
        }

        /// <summary>
        /// Create a new MarkedObjectSolve module.
        /// </summary>
        /// <param name="markedObjects">A list of objects that each have a list of marker IDs and the 3D points for their corners in OpenCV order.</param>
        /// <exception cref="NotImplementedException">Module is not implemented.</exception>
        /// <exception cref="Exception">Error in the input.</exception>
        public MarkedObjectSolve(List<Tuple<List<int>, List<Vector3>>> markedObjects)
        {
            if (!Module.IsModuleAvailable("MarkedObjectSolve"))
            {
                throw new NotImplementedException("Module unsupported");
            }
            
            List<MarkedObjectConfig> markedObjectConfigs = new List<MarkedObjectConfig>();
            foreach (Tuple<List<int>, List<Vector3>> markedObject in markedObjects)
            {
                if (markedObject.Item2.Count != markedObject.Item1.Count * 4)
                {
                    throw new Exception("Points must be 4 times as large as marker IDs.");
                }
                MarkedObjectConfig objectConfig = new MarkedObjectConfig();
                objectConfig.points = new List<SerializablePoint>();
                objectConfig.marker_ids = new List<int>();
                foreach (int markerId in markedObject.Item1)
                {
                    objectConfig.marker_ids.Add(markerId);
                }

                foreach (Vector3 point in markedObject.Item2)
                {
                    objectConfig.points.Add(new SerializablePoint(point));
                }
                markedObjectConfigs.Add(objectConfig);
            }
            MarkedObjectSolveConfig markedObjectSolveConfig = new MarkedObjectSolveConfig();
            markedObjectSolveConfig.objects = markedObjectConfigs;
            markedObjectSolveConfig.method = "iterative";
            Create("MarkedObjectSolve", JsonUtility.ToJson(markedObjectSolveConfig));
        }
        
        public MarkedObjectSolve(List<Tuple<List<int>, List<Vector3>>> markedObjects, SolveMethod method)
        {
            if (!Module.IsModuleAvailable("MarkedObjectSolve"))
            {
                throw new NotImplementedException("Module unsupported");
            }
            
            List<MarkedObjectConfig> markedObjectConfigs = new List<MarkedObjectConfig>();
            foreach (Tuple<List<int>, List<Vector3>> markedObject in markedObjects)
            {
                if (markedObject.Item2.Count != markedObject.Item1.Count * 4)
                {
                    throw new Exception("Points must be 4 times as large as marker IDs.");
                }
                MarkedObjectConfig objectConfig = new MarkedObjectConfig();
                objectConfig.points = new List<SerializablePoint>();
                objectConfig.marker_ids = new List<int>();
                foreach (int markerId in markedObject.Item1)
                {
                    objectConfig.marker_ids.Add(markerId);
                }

                foreach (Vector3 point in markedObject.Item2)
                {
                    objectConfig.points.Add(new SerializablePoint(point));
                }
                markedObjectConfigs.Add(objectConfig);
            }
            MarkedObjectSolveConfig markedObjectSolveConfig = new MarkedObjectSolveConfig();
            markedObjectSolveConfig.objects = markedObjectConfigs;

            switch (method)
            {
                case SolveMethod.Iterative:
                    markedObjectSolveConfig.method = "iterative";
                    break;
                case SolveMethod.EPnP:
                    markedObjectSolveConfig.method = "epnp";
                    break;
                default:
                    markedObjectSolveConfig.method = "iterative";
                    break;
            }
            
            Create("MarkedObjectSolve", JsonUtility.ToJson(markedObjectSolveConfig));
        }
    }
}