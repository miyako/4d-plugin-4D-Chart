#pragma once

#include "core/Document.h"

#include <cstdint>
#include <string>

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

// Opens a dialog panel (CT DO COMMAND) in an area shown on a form. Returns the CT error code:
// 4 when the area is offscreen, not shown, or the command is not available.
int32_t openAreaPanel(int32_t areaRef, int32_t command);

// Templates: "<area name>_" in the database folder, or on the server in client/server (area
// properties 0 and 1). loadTemplate returns true when one was found and loaded into the area.
bool loadTemplate(int32_t areaRef, const std::string& areaName);
// Go to Full Window / Return to Form (1012): the area's document in a resizable modal window (the
// chart_window form of the plugin's embedded chart_dialogs project). Returns the CT error code.
int32_t goToFullWindow(int32_t areaRef);

// File menu commands (api::isFileCommand): Open 1002, Save 1003, Save as 1004, Import 1013,
// Export selection as 1014 and Export 1015, through 4D's Select document dialog. Returns the CT
// error code (20 when the dialog is cancelled, 15 for Export selection with nothing selected).
int32_t fileCommand(int32_t areaRef, int32_t command);

// The name of an area shown on a form (empty for offscreen areas).
std::string areaName(int32_t areaRef);
int32_t saveTemplate(int32_t areaRef, const std::string& areaName);

// Re-evaluates the live text references of an area (4D process, main thread only).
void refreshReferences(int32_t areaRef);

// Stores 4D's tables and fields for the Paste Field, New chart and Print Merge panels.
void loadStructure();
// New chart (4002) from the panel: a chart of the table's current selection. Print Merge (1010)
// from the panel: as CT PRINT MERGE with the printing dialog.
int32_t newChartFromSelection(int32_t areaRef, int32_t chartType, const ct::ChartSource& source);
int32_t printMergeTable(int32_t areaRef, int32_t table);

}  // namespace ct::plugin
