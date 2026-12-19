# **4D Chart Modernization Project**

## **Revised Developer Architecture & Technical Specification**

**Revision:** 2.0\
**Date:** December 2026\
**Target implementation:** C++20\
**Integration target:** 4D Plugin SDK\
**Primary platforms:** macOS and Windows

# **1. Executive summary**

The objective is to create a modern, cross-platform replacement for the classic 4D Chart plugin.

The new implementation should preserve the original programming model and command interface as faithfully as practical, while replacing obsolete implementation technologies with modern equivalents.

The recommended architecture is:

| Area                       | Selected technology                                           |
| -------------------------- | ------------------------------------------------------------- |
| Implementation language    | C++20                                                         |
| 4D integration             | Official 4D Plugin SDK                                        |
| Interactive UI composition | Dear ImGui                                                    |
| Chart rendering            | Skia                                                          |
| Chart/document engine      | Custom C++ implementation                                     |
| Text editing               | Custom Unicode text editor and native platform input adapters |
| Vector output              | SVG, PDF                                                      |
| Raster output              | PNG, JPEG                                                     |
| Document persistence       | Versioned native format                                       |

The most important architectural decision is to keep the chart engine independent of both Dear ImGui and Skia.

Dear ImGui is the presentation and interaction layer. Skia is the rendering layer. Neither should own chart semantics, document structure, or editing rules.

**Core architectural principle:**

> 4D owns the application. The plugin owns its external-area interaction and chart editing. Dear ImGui composes the plugin UI. Native adapters handle platform text input. The chart core owns document semantics. Skia renders the chart and presentation. The SDK is the integration boundary.

# **2. Project objectives**

## **2.1 Functional objectives**

The replacement must provide:

1. Compatibility with the classic 4D Chart command model.
2. Data-driven chart creation and manipulation.
3. An interactive chart-editing interface.
4. Offscreen chart generation and rendering.
5. Onscreen chart editing inside a 4D form.
6. Modern vector and raster export.
7. Cross-platform operation on macOS and Windows.
8. Unicode support throughout the public API and document model.
9. A modern, high-definition interface.
10. Light and dark appearance support.

## **2.2 Compatibility objectives**

The original 4D Chart API is the behavioral reference.

Preserve:

- Original command names.
- Original command organization.
- Original parameter semantics where practical.
- Original chart concepts and editing operations.
- Existing data-driven chart workflows.

Modernize:

- ASCII strings to Unicode.
- 16-bit integer interfaces to 32-bit integers.
- QuickDraw PICT dependencies to modern image formats.
- Obsolete drawing and UI implementation details.
- Platform-specific rendering dependencies.

Compatibility should be deliberate rather than superficial. Where behavior must change, document the difference explicitly.

## **2.3 Non-goals**

The project is not intended to:

- Reimplement the 4D application itself.
- Introduce a separate application window or independent event loop.
- Make the chart engine dependent on Dear ImGui.
- Make the chart document model dependent on Skia.
- Require Qt as an additional GUI framework.
- Depend on Python for the production implementation.

# **3. Architecture**

## **3.1 Architectural overview**

The system should be divided into five principal layers.

\#chatgpt-mermaid-\_r_v1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_v1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_v1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_v1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_v1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_v1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_v1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_v1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_v1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_v1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_v1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_v1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_v1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_v1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_v1\_ p{margin:0;}#chatgpt-mermaid-\_r_v1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_v1\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_v1\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_v1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_v1\_ .label text,#chatgpt-mermaid-\_r_v1\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_v1\_ .node rect,#chatgpt-mermaid-\_r_v1\_ .node circle,#chatgpt-mermaid-\_r_v1\_ .node ellipse,#chatgpt-mermaid-\_r_v1\_ .node polygon,#chatgpt-mermaid-\_r_v1\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_v1\_ .rough-node .label text,#chatgpt-mermaid-\_r_v1\_ .node .label text,#chatgpt-mermaid-\_r_v1\_ .image-shape .label,#chatgpt-mermaid-\_r_v1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_v1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_v1\_ .rough-node .label,#chatgpt-mermaid-\_r_v1\_ .node .label,#chatgpt-mermaid-\_r_v1\_ .image-shape .label,#chatgpt-mermaid-\_r_v1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_v1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_v1\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_v1\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_v1\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_v1\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_v1\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_v1\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_v1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_v1\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_v1\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_v1\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_v1\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_v1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_v1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_v1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_v1\_ .icon-shape,#chatgpt-mermaid-\_r_v1\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_v1\_ .icon-shape p,#chatgpt-mermaid-\_r_v1\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_v1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_v1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_v1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_v1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_v1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_v1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_v1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_v1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_v1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_v1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_v1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_v1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_v1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_v1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_v1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_v1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_v1\_ .node rect,#chatgpt-mermaid-\_r_v1\_ .node circle,#chatgpt-mermaid-\_r_v1\_ .node ellipse,#chatgpt-mermaid-\_r_v1\_ .node polygon,#chatgpt-mermaid-\_r_v1\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_v1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_v1\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2,2;}#chatgpt-mermaid-\_r_v1\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_v1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_v1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}4D Application4D Plugin SDK AdapterInteractive Presentation LayerChart Core / Document EngineRendering and ExportDear ImGuiNative Text Input AdaptersSkiaSVG / PDF / PNG / JPEG

### **Layer A: 4D application**

The host application owns:

- Application lifecycle.
- Form lifecycle.
- Main event loop.
- Application menus.
- Window management.
- Application-level focus.
- Database and record integration.

The plugin must cooperate with these responsibilities rather than duplicate them.

### **Layer B: SDK adapter**

The SDK adapter is the boundary between 4D and the plugin.

Responsibilities:

- Plugin initialization and shutdown.
- External-area registration and lifecycle.
- Event translation.
- Focus management.
- Redraw scheduling.
- Host drawing-context access.
- Command registration and dispatch.
- Host clipboard and menu integration where supported.

No chart-specific business logic should live here.

### **Layer C: interactive presentation**

This layer owns the interactive editing experience.

Components:

- Dear ImGui.
- Platform-specific input adapters.
- Selection and hover presentation.
- Toolbars and contextual controls.
- Keyboard and mouse interaction.
- Presentation state for each external area.

It translates user interaction into operations on the chart core.

### **Layer D: chart core**

This is the central implementation.

It owns:

- Chart documents.
- Chart objects.
- Data series.
- Axes.
- Legends.
- Labels.
- Text objects.
- Shapes and annotations.
- Formatting.
- Selection semantics.
- Editing operations.
- Undo and redo.
- Document serialization.

This layer must not depend on Dear ImGui, Skia, or the 4D SDK.

### **Layer E: rendering and export**

This layer converts chart documents into visual output.

Responsibilities:

- Layout.
- Coordinate transformations.
- Text measurement and layout.
- Paths and shapes.
- Raster rendering.
- Vector rendering.
- Export.
- Image embedding.

Skia is the recommended rendering foundation.

# **4. Dear ImGui integration**

## **4.1 Why Dear ImGui**

Dear ImGui is the preferred interactive UI framework.

The plugin is embedded inside 4D, which already owns the application framework and event loop. Introducing Qt would create a second GUI framework inside an application that already manages its own windows, event processing, and controls.

Dear ImGui is a more suitable composition layer for this embedded environment.

Advantages:

- Lightweight integration.
- No independent application event loop.
- Immediate-mode interaction model.
- Customizable widgets.
- Explicit control over presentation.
- Suitable for toolbars, inspectors, palettes, and contextual UI.
- Good fit for a plugin-owned editing interface.

## **4.2 Responsibilities**

Dear ImGui should implement:

- Toolbars.
- Menus and popups.
- Property inspectors.
- Object selection handles.
- Contextual controls.
- Interactive panels.
- Editing affordances.
- Keyboard and mouse interaction routing.

## **4.3 What Dear ImGui must not own**

Dear ImGui must not become the chart engine.

It should not own:

- Chart object definitions.
- Chart document persistence.
- Chart geometry as authoritative document data.
- Chart-specific undo history.
- Data series.
- Axis calculations.
- Chart layout semantics.
- Export logic.

The chart core must remain usable without Dear ImGui.

## **4.4 Context management**

Each interactive external area should have an associated presentation context.

A possible structure:

```
struct AreaInstance {
    DocumentId documentId;

    ImGuiContext* imguiContext;

    InputState input;
    SelectionState selection;

    RenderSurface renderSurface;

    LogicalSize logicalSize;
    float deviceScale;

    bool dirty;
};
```

This is an illustrative structure, not a final ABI.

The implementation must decide whether to use a separate ImGui context per area or a carefully managed shared context. Multiple independently editable areas must not accidentally share transient selection, focus, or input state.

# **5. Text editing and Unicode input**

This is one of the highest-risk areas of the project.

Dear ImGui's normal text input facilities should not be assumed to provide everything required for a fully integrated native text editor embedded inside 4D.

The plugin needs a dedicated text-editing architecture.

## **5.1 Text editor responsibilities**

The text subsystem should support:

- Unicode text.
- UTF-8 storage or another explicitly defined internal representation.
- Cursor movement.
- Selection.
- Insertion and deletion.
- Clipboard operations.
- Undo and redo.
- Multiline text.
- Text layout.
- Font fallback.
- Bidirectional text where required.
- IME composition.
- Marked text.
- Candidate-window positioning.

## **5.2 Native platform adapters**

Implement separate platform-specific input adapters.

**macOS**

Investigate native text input integration using the appropriate Cocoa text-input mechanisms, including `NSTextInputClient` where applicable.

**Windows**

Investigate Windows Text Services Framework (TSF) and the appropriate native input method integration.

The adapters should translate platform input into a common internal text-editing interface.

```
class TextInputAdapter {
public:
    virtual ~TextInputAdapter() = default;

    virtual void setFocused(bool focused) = 0;
    virtual void insertText(std::u32string_view text) = 0;
    virtual void setMarkedText(std::u32string_view text) = 0;
    virtual void unmarkText() = 0;
    virtual void setSelection(TextRange range) = 0;
};
```

The exact interface should be refined after platform prototypes.

## **5.3 Important SDK limitation**

The 4D SDK's keyboard events should not be treated as a complete modern Unicode text-input system.

The existence of keyboard callbacks or text-editing-related SDK functions does not establish that the SDK provides all the facilities required for:

- IME composition.
- Marked text.
- Candidate-window placement.
- Native text selection.
- Modern Unicode editing.

These capabilities must be investigated and prototyped on both platforms.

# **6. Rendering architecture**

## **6.1 Skia**

Skia is the recommended rendering engine.

It provides a modern 2D graphics foundation suitable for:

- Paths.
- Curves.
- Shapes.
- Text.
- Gradients.
- Clipping.
- Transformations.
- Raster surfaces.
- Vector-oriented drawing operations.

It also supports the high-quality rendering requirements of the replacement.

## **6.2 Rendering independence**

The chart core should produce rendering instructions or a rendering-independent scene representation.

Skia consumes that representation.

Conceptually:

```
Chart Document
      |
      v
Chart Layout
      |
      v
Scene / Drawing Representation
      |
      v
Skia Renderer
      |
      +----> Interactive Surface
      |
      +----> PNG
      |
      +----> JPEG
      |
      +----> PDF
      |
      +----> SVG
```

Do not store Skia objects as the authoritative representation of chart objects.

## **6.3 ImGui and Skia composition**

Dear ImGui and Skia need to coexist in the same external area.

The initial implementation should favor a CPU-first rendering path:

1. Generate the chart presentation using Skia.
2. Render the Dear ImGui interface.
3. Composite the output into the host drawing context.
4. Present the result during the SDK's redraw lifecycle.

A GPU-backed path can be investigated later.

Do not make GPU integration a prerequisite for the first functional prototype.

## **6.4 Export**

The export subsystem should support:

| Format | Intended use              |
| ------ | ------------------------- |
| PNG    | Lossless raster export    |
| JPEG   | Compressed raster export  |
| PDF    | Document and print output |
| SVG    | Scalable vector output    |

Export must work independently of the interactive UI.

# **7. 4D Plugin SDK integration**

## **7.1 External areas**

The interactive chart should be implemented as a plugin-managed external area embedded in a 4D form.

The plugin should not create an independent application window for the chart editor.

The SDK adapter should handle the external-area lifecycle and events.

## **7.2 Lifecycle**

The implementation should explicitly handle:

- Area initialization.
- Area destruction.
- Area update.
- Area idle.
- Focus acquisition.
- Focus loss.
- Selection and deselection.
- Mouse interaction.
- Keyboard interaction.
- Drag and drop.
- Clipboard commands.
- Record loading and saving where applicable.

The exact event names and signatures must be verified against the SDK headers used by the build.

## **7.3 Area state**

Use the SDK's area-reference facilities, including `PA_SetAreaReference()` and `PA_GetAreaReference()` where appropriate, to associate plugin state with an external area.

Each area must maintain independent state.

Avoid global mutable state for:

- Current document.
- Current selection.
- Current input composition.
- Current viewport.
- Current undo context.

## **7.4 Drawing context**

The SDK provides platform-specific drawing-context access, including:

- GrafPort on macOS.
- HDC on Windows through `PA_GetUpdateHDC()`.

The implementation should use the host-provided drawing context within the SDK's documented lifecycle.

Do not assume that the drawing context can be retained and used later.

The lifetime, clipping, coordinate system, pixel format, alpha behavior, and device scale must be verified.

## **7.5 Redraw scheduling**

Use the SDK redraw mechanism, including `PA_RequestRedraw()` where appropriate.

The external-area update callback should perform the actual presentation.

Do not use the idle callback as a high-frequency animation or rendering loop.

The plugin should maintain a dirty flag and request redraw when necessary.

## **7.6 Focus and keyboard handling**

Investigate:

- `PA_SetAreaFocusable()`.
- Select and deselect events.
- `PA_DontTakeEvent()`.
- `PA_GotoNextField()`.
- `PA_GotoPreviousField()`.

The plugin must cooperate with 4D's focus model.

It must distinguish between:

- Events handled by the chart editor.
- Events that should be passed back to 4D.
- Events that should trigger host-level commands.

## **7.7 Edit menu integration**

The SDK's edit-command events and `PA_UpdateEditMenu()` should be investigated for integration with:

- Undo.
- Cut.
- Copy.
- Paste.
- Select All.

The chart editor should integrate with the host's editing conventions wherever supported.

## **7.8 SDK verification requirement**

Before committing to the detailed implementation, audit the exact SDK headers and implementation files.

In particular:

- `PublicTypes.h`
- `4DPluginAPI.h`
- `EntryPoints.h`
- `4DPluginAPI.c`

Verify the exact declarations and semantics of:

- `PA_AreaEvent`.
- `PA_PluginProperties`.
- `PA_GetClick()`.
- `PA_GetKey()`.
- `PA_GetAreaRect()`.
- `PA_GetUpdateHDC()`.
- Area references.
- Native window or view handles.
- Callback threading.
- Reentrancy.
- Drawing-context lifetime.

The SDK's per-command thread-safety declaration must not be interpreted as a blanket guarantee for external-area callbacks.

# **8. Threading model**

The implementation should have three execution domains.

| Domain                       | Responsibilities                                   | Threading policy                                     |
| ---------------------------- | -------------------------------------------------- | ---------------------------------------------------- |
| Chart core                   | Document operations, geometry, data, serialization | Thread-safe where practical                          |
| Offscreen rendering          | Rendering and export without host UI               | Thread-safe where practical                          |
| Interactive host integration | SDK callbacks, ImGui, native input, host drawing   | Treat as host/main-thread constrained until verified |

## **8.1 Offscreen operation**

Offscreen chart creation and rendering should be independent of the interactive editor.

The same chart document should be usable for:

- Programmatic chart creation.
- Background rendering.
- Export.
- Interactive editing.

## **8.2 Interactive operation**

All SDK callbacks and host drawing operations must respect the host's actual threading requirements.

Do not assume that a command marked thread-safe can safely access an external area's UI state.

## **8.3 Synchronization**

The chart core should expose clear ownership and synchronization rules.

Avoid sharing mutable document objects freely between rendering and editing threads.

Use immutable snapshots or another explicit synchronization strategy for rendering.

# **9. Chart document model**

The chart document is the authoritative representation of a chart.

It must not depend on the UI or renderer.

A conceptual structure:

```
ChartDocument
 ├── DocumentProperties
 ├── ChartProperties
 ├── DataSources
 ├── Series[]
 ├── Axes[]
 ├── Legends[]
 ├── Titles[]
 ├── Labels[]
 ├── TextObjects[]
 ├── Shapes[]
 ├── Annotations[]
 └── Resources[]
```

The final object model must be derived from the original 4D Chart command and functionality reference.

## **9.1 Editing operations**

Document mutations should be explicit operations.

Examples:

- Create object.
- Delete object.
- Move object.
- Resize object.
- Change formatting.
- Change data.
- Change axis properties.
- Change chart type.

The document engine should be responsible for validation and state changes.

## **9.2 Undo and redo**

Undo and redo belong in the chart core, not in Dear ImGui.

The editor should invoke document operations and expose the resulting undo state to the interface.

The undo model should support grouping related editing operations.

# **10. Legacy API compatibility**

The original 4D Chart API is the compatibility reference.

Create a compatibility layer that separates public command semantics from the internal chart engine.

```
4D Command
    |
    v
Compatibility Layer
    |
    v
Chart Core
```

This makes it possible to modernize internal implementation without changing the public API unnecessarily.

## **10.1 Compatibility requirements**

- Preserve command names.
- Preserve command families.
- Preserve parameter ordering where practical.
- Preserve established semantics.
- Document intentional deviations.
- Replace obsolete data types.
- Use Unicode consistently.
- Use 32-bit integers for the modernized public interfaces.

## **10.2 API documentation**

Create a command-by-command compatibility matrix.

| Field            | Description                            |
| ---------------- | -------------------------------------- |
| Original command | Original 4D Chart command name         |
| Original syntax  | Original parameter syntax              |
| Modern syntax    | New implementation syntax              |
| Behavior         | Expected behavior                      |
| Compatibility    | Exact, adapted, or unsupported         |
| Notes            | Differences and implementation details |

Do not invent or silently omit original commands. The complete command inventory must come from the original language reference.

# **11. Persistence and resources**

The replacement should use a versioned native document format.

The format should support:

- Document metadata.
- Chart configuration.
- Data series.
- Objects.
- Formatting.
- Embedded resources.
- Font references.
- Image references.
- Version information.

The file format should be independent of Skia and Dear ImGui.

## **11.1 Versioning**

Every saved document should identify its format version.

The implementation should provide a migration strategy for future versions.

## **11.2 Legacy import**

Legacy document import should be a separate subsystem.

Do not assume that the original document representation can be reproduced from the API reference alone.

Actual legacy sample files are required to establish import compatibility and test coverage.

# **12. 3D charts**

The initial implementation should prioritize the 2D chart engine.

For 3D functionality, begin with a custom 2.5D projection approach if it can reproduce the required behavior.

This avoids introducing a full 3D engine prematurely.

The implementation should separate:

- 3D chart data and semantics.
- Projection and camera parameters.
- Rendering.
- Interactive manipulation.

A more sophisticated GPU-based 3D implementation can be evaluated if the required functionality justifies it.

# **13. Build system and dependencies**

Use a modern C++20 build system, preferably CMake.

Dependencies should be kept explicit and minimized.

| Dependency             | Purpose                |
| ---------------------- | ---------------------- |
| Official 4D Plugin SDK | Host integration       |
| Dear ImGui             | Interactive UI         |
| Skia                   | Graphics and rendering |
| C++ standard library   | Core implementation    |

Additional dependencies should be introduced only when they solve a concrete requirement.

Pay particular attention to:

- macOS and Windows build reproducibility.
- Static versus dynamic linking.
- Plugin binary size.
- Dependency licensing.
- SDK version compatibility.
- Compiler and standard-library compatibility.

The chart core should be buildable and testable without loading the 4D plugin.

# **14. Proof-of-concept milestones**

The following prototypes should be completed before committing to the full implementation.

## **POC 1: SDK external-area lifecycle**

Demonstrate:

- Plugin registration.
- External-area creation.
- Initialization and destruction.
- Mouse and keyboard events.
- Focus acquisition and release.
- Redraw scheduling.

**Acceptance:** A minimal custom external area operates reliably inside a real 4D form on both platforms.

## **POC 2: Skia rendering inside 4D**

Demonstrate:

- Skia surface creation.
- Chart rendering.
- Transfer or composition into the SDK drawing context.
- Correct clipping.
- Correct scaling.
- Correct redraw behavior.

**Acceptance:** A Skia-rendered chart appears correctly inside the external area on macOS and Windows.

## **POC 3: Dear ImGui integration**

Demonstrate:

- ImGui rendering.
- Mouse input.
- Keyboard input.
- Focus handling.
- Multiple area instances.
- Composition with Skia output.

**Acceptance:** A small editing interface works inside the external area without introducing a separate application window or event loop.

## **POC 4: Native Unicode text input**

Demonstrate:

- Unicode text entry.
- Japanese IME composition.
- Candidate-window positioning.
- Text selection.
- Clipboard operations.
- Focus transitions.

**Acceptance:** Text editing works correctly on both macOS and Windows, including Japanese input.

## **POC 5: Thread-safe offscreen rendering**

Demonstrate:

- Programmatic chart creation.
- Offscreen rendering.
- Export.
- Concurrent rendering where supported.
- No dependency on an active UI context.

**Acceptance:** Offscreen chart rendering can operate independently of the interactive editor, subject to documented thread-safety rules.

## **POC 6: Export parity**

Demonstrate:

- PNG.
- JPEG.
- PDF.
- SVG.

**Acceptance:** The same chart document produces consistent visual results across interactive rendering and export, within the expected differences between raster and vector output.

# **15. Implementation sequence**

The recommended implementation order is:

| Phase | Work                                            |
| ----- | ----------------------------------------------- |
| 1     | Audit original API and SDK                      |
| 2     | Build and test minimal plugin external area     |
| 3     | Implement chart document model                  |
| 4     | Implement core chart layout                     |
| 5     | Integrate Skia                                  |
| 6     | Integrate Dear ImGui                            |
| 7     | Implement native text input adapters            |
| 8     | Implement editing and undo/redo                 |
| 9     | Implement legacy command compatibility          |
| 10    | Implement document persistence                  |
| 11    | Implement image and document export             |
| 12    | Implement remaining chart types and 3D features |
| 13    | Compatibility and performance testing           |

The first milestone should not be a complete chart editor. It should be a reliable, cross-platform external-area prototype proving that the SDK, Dear ImGui, Skia, and native text input can coexist.

# **16. Risks and unresolved questions**

These items require technical verification rather than assumptions.

| Risk                      | Required investigation                                                |
| ------------------------- | --------------------------------------------------------------------- |
| Native window/view access | Determine whether the SDK exposes usable native handles               |
| Text input                | Verify full IME support on macOS and Windows                          |
| Drawing context           | Establish context lifetime, pixel format, alpha, and clipping         |
| DPI                       | Verify logical versus physical coordinates and backing scale          |
| Callback threading        | Establish actual callback thread and reentrancy rules                 |
| ImGui integration         | Verify reliable composition with the host drawing context             |
| GPU rendering             | Determine whether GPU-backed surfaces are practical inside the plugin |
| Legacy compatibility      | Obtain original sample files and test cases                           |
| API completeness          | Build a full command inventory from the original reference            |

Do not treat any of these as solved merely because the SDK exposes a related function.

# **17. Final architectural decisions**

The following decisions are recommended as the baseline for implementation.

| Decision               | Selection                                       |
| ---------------------- | ----------------------------------------------- |
| Language               | C++20                                           |
| Host integration       | Official 4D Plugin SDK                          |
| Interactive UI         | Dear ImGui                                      |
| Rendering              | Skia                                            |
| Chart engine           | Custom, renderer-independent C++ core           |
| Text input             | Native platform adapters                        |
| Text model             | Unicode                                         |
| Integer model          | 32-bit public integers                          |
| Raster export          | PNG, JPEG                                       |
| Vector/document export | SVG, PDF                                        |
| Offscreen rendering    | Independent of interactive UI                   |
| Interactive UI         | Host-managed external area                      |
| 3D strategy            | Begin with custom 2.5D where appropriate        |
| GPU                    | Optional optimization after CPU-first prototype |

**The most important implementation constraint is separation of responsibilities.**

The chart core must remain independent of the host SDK, Dear ImGui, and Skia. The SDK adapter must remain thin. Dear ImGui must remain a presentation layer. Native text input must be handled explicitly rather than assumed to work through ordinary keyboard callbacks.

This separation is what makes the project maintainable, testable, and portable.

# **18. Reference material and verification**

The implementation team should use the following as primary references:

1. **4D Chart 2004 Language Reference** — authoritative source for original commands, syntax, and behavior.
2. **4D 2003 User Reference** — reference for the original chart editing interface and user interaction model.
3. **Official 4D Plugin SDK** — authoritative source for plugin integration and external-area behavior.
4. **Dear ImGui** — interactive UI composition.
5. **Skia** — rendering foundation.
6. **miyako/4d-plugin-template** — practical reference for 4D plugin project organization.

The exact SDK declarations and behavior must be verified against the version used for development. The original API reference and actual legacy files must determine compatibility; this specification does not replace those sources.