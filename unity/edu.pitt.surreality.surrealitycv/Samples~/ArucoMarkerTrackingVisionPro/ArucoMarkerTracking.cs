using System.Collections.Generic;
using SurrealityCV;
using SurrealityCV.Module.Points2D;
using SurrealityCV.Module.Pose3D;
using SurrealityCV.Module.Sink;
using SurrealityCV.Module.Video;
using UnityEngine;

public class ArucoMarkerTracking : MonoBehaviour
{
    public GameObject markerPrefab;
    public float markerSize = 0.1f;
    
    private Pipeline _pl;
    
    private readonly Dictionary<int, GameObject> _markers = new Dictionary<int, GameObject>();
    
    
    // Start is called once before the first execution of Update after the MonoBehaviour is created
    void Start()
    {
        _pl = new Pipeline();
        DefaultVideoSource videoSource = new DefaultVideoSource();
        ArucoDetector arucoDetector = new ArucoDetector(ArucoDetector.DictionaryType.DICT_4X4_50);
        EzMarkerSolve markerSolve = new EzMarkerSolve(markerSize);
        BufferCallbackSink cbSink = new Poses3dCallbackSink(buffer =>
        {
            if (buffer.GetNumStreams() < 1)
            { 
                return;
            }

            SurrealityCV.Buffer.BufferStream bStr = buffer.GetStream(0);
            // No ArUco markers detected
            if (bStr.GetHeight() == 0)
            {
                return;
            }
            // Copy the pose data
            float[] poseData = bStr.GetFloatData();
            HashSet<int> seenMarkers = new HashSet<int>();
            for (int i = 0; i < bStr.GetHeight(); i++)
            {
                int markerId = (int)poseData[i * 7];
                Vector3 markerRotVec = new Vector3(poseData[i * 7 + 1],  poseData[i * 7 + 2], poseData[i * 7 + 3]);
                Vector3 markerPosition = new Vector3(poseData[i * 7 + 4], poseData[i * 7 + 5], poseData[i * 7 + 6]);
                
                // Rodigues conversion
                float angle = markerRotVec.magnitude;
                Quaternion markerRotQuat = Quaternion.AngleAxis(angle * Mathf.Rad2Deg, markerRotVec.normalized);

                if (_markers.ContainsKey(markerId))
                {
                    _markers[markerId].transform.position = markerPosition;
                    _markers[markerId].transform.rotation = markerRotQuat;
                }
                else
                {
                    GameObject markerObj = Instantiate(markerPrefab);
                    markerObj.transform.position = markerPosition;
                    markerObj.transform.rotation = markerRotQuat;
                    _markers.Add(markerId, markerObj);
                }
                
                seenMarkers.Add(markerId);
            }
            // Compute which marker game objects need to be removed
            HashSet<int> toRemove = new HashSet<int>(_markers.Keys);
            toRemove.ExceptWith(seenMarkers);
            foreach (int markerId in toRemove)
            {
                Destroy(_markers[markerId]);
                _markers.Remove(markerId);
            }
            
        });
        _pl.AddModule(videoSource);
        _pl.AddModule(arucoDetector);
        _pl.AddModule(markerSolve);
        _pl.AddModule(cbSink);
        _pl.Start();
    }
}
