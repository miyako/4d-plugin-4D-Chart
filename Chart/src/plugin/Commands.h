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

// Prints an area's document page (CT PRINT, File > Print). Returns the CT error code.
int32_t printArea(int32_t areaRef, bool cancellable, bool dialog);

// File > Page Setup for an area (system dialog). Returns the CT error code.
int32_t pageSetupArea(int32_t areaRef);

// Re-evaluates the live text references of an area (4D process, main thread only).
void refreshReferences(int32_t areaRef);

}  // namespace ct::plugin
