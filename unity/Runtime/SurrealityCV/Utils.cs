using System.Collections.Generic;

namespace SurrealityCV.Utils
{
    [System.Serializable]
    public class JsonableListWrapper<T>
    {
        public List<T> list;
        public JsonableListWrapper(List<T> list) => this.list = list;
    }

}