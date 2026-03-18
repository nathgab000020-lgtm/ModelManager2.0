#ifndef SKP_PLUGIN_H
#define SKP_PLUGIN_H

#ifdef _WIN32
    #define PLUGIN_API __declspec(dllexport)
#else
    #define PLUGIN_API
#endif

#include <vector>
#include "../../include/Mesh.h"

typedef void (*AddMeshCallback)(const Vertex* vertices, size_t vCount, const unsigned int* indices, size_t iCount);
typedef void (*AddMeshToNodeCallback)(const Vertex* vertices, size_t vCount, const unsigned int* indices, size_t iCount, int nodeId);
typedef int (*AddNodeCallback)(const char* name, int parentId, const float* transform, const char* prototypeName);

extern "C" {
    PLUGIN_API void InitializePlugin();
    PLUGIN_API void ShutdownPlugin();
    PLUGIN_API const char* GetPluginName();
    PLUGIN_API const char* GetSupportedExtensions();
    PLUGIN_API bool LoadModelData(const char* path, AddMeshCallback callback);
    PLUGIN_API bool LoadModelHierarchy(const char* path, AddMeshToNodeCallback meshCb, AddNodeCallback nodeCb);
}

#endif
