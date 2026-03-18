#ifndef PLUGIN_MANAGER_H
#define PLUGIN_MANAGER_H

#include <string>
#include <vector>
#include <windows.h>
#include <iostream>
#include "Mesh.h"

typedef void (*PluginFunc)();
typedef const char* (*PluginStringFunc)();
typedef void (*AddMeshCallback)(const Vertex* vertices, size_t vCount, const unsigned int* indices, size_t iCount);
typedef void (*AddMeshToNodeCallback)(const Vertex* vertices, size_t vCount, const unsigned int* indices, size_t iCount, int nodeId);
typedef int (*AddNodeCallback)(const char* name, int parentId, const float* transform, const char* prototypeName);
typedef bool (*PluginImportFunc)(const char* path, AddMeshCallback callback);
typedef bool (*PluginImportHierarchyFunc)(const char* path, AddMeshToNodeCallback meshCb, AddNodeCallback nodeCb);

class PluginManager {
public:
    struct PluginInfo {
        std::string name;
        std::string extensions;
        HMODULE handle;
        PluginImportFunc importFunc;
        PluginImportHierarchyFunc importHierarchyFunc;
    };

    static void LoadPlugins(const std::string& directory) {
        if (!CreateDirectoryA(directory.c_str(), NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
            std::cerr << "Plugin directory not found: " << directory << std::endl;
        }

        std::string searchPath = directory + "/*.dll";
        WIN32_FIND_DATAA findData;
        HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

        if (hFind != INVALID_HANDLE_VALUE) {
            do {
                // Skip non-plugin dependency DLLs
                if (_stricmp(findData.cFileName, "SketchUpAPI.dll") == 0) continue;

                std::string dllPath = directory + "/" + findData.cFileName;
                // Use LOAD_WITH_ALTERED_SEARCH_PATH so the plugin can find its own dependencies in its folder
                HMODULE hModule = LoadLibraryExA(dllPath.c_str(), NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
                if (hModule) {
                    PluginFunc initFunc = (PluginFunc)GetProcAddress(hModule, "InitializePlugin");
                    if (!initFunc) {
                        FreeLibrary(hModule);
                        continue; // Not a valid plugin
                    }

                    PluginInfo info;
                    info.handle = hModule;
                    
                    PluginStringFunc getName = (PluginStringFunc)GetProcAddress(hModule, "GetPluginName");
                    PluginStringFunc getExts = (PluginStringFunc)GetProcAddress(hModule, "GetSupportedExtensions");
                    PluginImportFunc import = (PluginImportFunc)GetProcAddress(hModule, "LoadModelData");
                    PluginImportHierarchyFunc importHierarchy = (PluginImportHierarchyFunc)GetProcAddress(hModule, "LoadModelHierarchy");
                    
                    info.name = getName ? getName() : findData.cFileName;
                    info.extensions = getExts ? getExts() : "";
                    info.importFunc = import;
                    info.importHierarchyFunc = importHierarchy;
                    
                    std::cout << "Successfully loaded plugin: " << info.name << " [" << info.extensions << "]" << std::endl;
                    if (info.importHierarchyFunc) std::cout << "  -> Found hierarchy importer logic." << std::endl;
                    else if (info.importFunc) std::cout << "  -> Found flat importer logic." << std::endl;
                    
                    plugins.push_back(info);
                    
                    initFunc();
                } else {
                    DWORD error = GetLastError();
                    std::cerr << "Failed to load plugin: " << findData.cFileName << " (Error code: " << error << ")" << std::endl;
                }
            } while (FindNextFileA(hFind, &findData));
            FindClose(hFind);
        }
    }

    static const std::vector<PluginInfo>& GetPlugins() {
        return plugins;
    }

    static void UnloadPlugins() {
        for (auto& plugin : plugins) {
            PluginFunc shutdownFunc = (PluginFunc)GetProcAddress(plugin.handle, "ShutdownPlugin");
            if (shutdownFunc) shutdownFunc();
            FreeLibrary(plugin.handle);
        }
        plugins.clear();
    }

private:
    static std::vector<PluginInfo> plugins;
};

#endif
