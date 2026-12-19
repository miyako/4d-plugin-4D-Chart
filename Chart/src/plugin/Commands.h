#pragma once

#include "4DPluginAPI.h"

#include <cstdint>

namespace ct::plugin {

// Dispatches a CT command selector (2..116). Returns false for unknown selectors.
bool dispatchCommand(PA_long32 selector, PA_PluginParameters params);

// Plugin area entry point (selector 1).
void areaEvent(PA_PluginParameters params);

// Process and plugin lifecycle.
void processClosed(int32_t process);
void pluginDeinit();

}  // namespace ct::plugin
