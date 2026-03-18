#include "PluginManager.h"

std::vector<PluginManager::PluginInfo> PluginManager::plugins;

// This implementation is mostly header-only due to static member requirements.
// But we keep the .cpp for completeness and potential future logic.
