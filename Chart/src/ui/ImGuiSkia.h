// Renders Dear ImGui draw data with Skia (CPU raster), honoring the ImGui 1.92+ texture protocol.
#pragma once

struct ImDrawData;
class SkCanvas;

namespace ct::ui {

// Processes texture requests and draws the frame into `canvas` (device pixels).
void renderImGui(ImDrawData* data, SkCanvas* canvas);

// Loads a platform UI font into the current ImGui context (falls back to the built-in font).
void loadPlatformFont(float sizePixels);

}  // namespace ct::ui
