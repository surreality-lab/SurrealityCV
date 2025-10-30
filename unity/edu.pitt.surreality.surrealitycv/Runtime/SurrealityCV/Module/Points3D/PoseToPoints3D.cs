using System;
using System.Collections.Generic;
using UnityEngine;

namespace SurrealityCV.Module.Points3D
{
    public class PoseToPoints3D : Module
    {
        [Serializable]
        private struct PoseToPointsPointConfig
        {
            public float x;
            public float y;
            public float z;
        }
        
        [Serializable]
        private struct PoseToPointsLabelConfig
        {
            public int label;
            public List<PoseToPointsPointConfig> points;
        }
        
        [Serializable]
        private struct PoseToPointsConfig
        {
            public List<PoseToPointsLabelConfig> labels_to_points;
        }

        public PoseToPoints3D(Dictionary<int, List<Vector3>> labelsToPoints)
        {
            if (!Module.IsModuleAvailable("PoseToPoints3D"))
            {
                throw new NotImplementedException("PoseToPoints3D module not available");
            }

            PoseToPointsConfig cfg;
            cfg.labels_to_points = new List<PoseToPointsLabelConfig>();
            foreach (var label in labelsToPoints.Keys)
            {
                PoseToPointsLabelConfig labelCfg;
                labelCfg.label = label;
                labelCfg.points = new List<PoseToPointsPointConfig>();

                foreach (var pt in labelsToPoints[label])
                {
                    PoseToPointsPointConfig ptCfg;
                    ptCfg.x = pt.x;
                    ptCfg.y = pt.y;
                    ptCfg.z = pt.z;
                    labelCfg.points.Add(ptCfg);
                }
                
                cfg.labels_to_points.Add(labelCfg);
            }
            
            Create("PoseToPoints3D", JsonUtility.ToJson(cfg));
        }
    }
}