# 4D Chart Modern Clone
## Developer Design and Technical Specification

**Document status:** Consolidated implementation specification  
**Date:** 19 December 2026  
**Target platforms:** macOS and Windows  
**Host:** 4D application using the official 4D Plug-in SDK  
**Primary implementation language:** C++20  
**Primary renderer:** Skia  
**Compatibility target:** Classic 4D Chart command model, based on the 2004 Language Reference

---

## 1. Purpose and product definition

Build a modern, cross-platform replacement for the classic 4D Chart plug-in. The product has two inseparable faces:

1. **Programming interface:** a command suite retaining the classic `CT ...` naming, parameter order, command semantics, area model, event vocabulary, error behavior, chart types, and object-editing operations as closely as practical.
2. **Interactive chart/document interface:** a modern editor hosted in 4D form areas and modeless plug-in windows, supporting data-driven charts and drawing objects with high-definition rendering, Unicode text, current input devices, and light/dark appearance.

The implementation must preserve the original programming model rather than merely produce visually similar charts. The target is a retained chart/document engine controlled by the legacy-style command language.

### 1.1 Normative language

The words **MUST**, **MUST NOT**, **SHOULD**, **SHOULD NOT**, and **MAY** indicate requirement strength.

- **MUST**: required for compatibility or product correctness.
- **SHOULD**: expected unless a documented technical reason prevents it.
- **MAY**: optional extension or later-phase feature.

### 1.2 Product goals

- Preserve the public `CT` command surface and command ordering/meaning from the 2004 Language Reference.
- Preserve the three original area modes: form plug-in area, modeless external window, and offscreen area.
- Preserve the special default area (`area = -1`) as an inheritable template.
- Support both chart creation from arrays and chart creation from 4D database selections/fields.
- Support drawing objects, selection, editing, alignment, object attributes, menus/commands, and event callbacks.
- Produce crisp output at arbitrary display scale and print resolution.
- Modernize strings to Unicode; use 32-bit integers at the command boundary and safe 64-bit internal arithmetic where appropriate.
- Replace QuickDraw PICT as the modern image representation with PNG, JPEG, PDF, and SVG support.
- Keep pure offscreen work thread-safe and independent of GUI/window state.
- Restrict onscreen UI and host-area operations to the 4D/main UI thread.
- Integrate with the existing `miyako/4d-plugin-template` build and release pipeline rather than creating a parallel build system.

### 1.3 Non-goals for the first release

- Reproducing the original binary PICT format byte-for-byte.
- Implementing a general-purpose 3D scene editor.
- Replacing 4D's form system, database, or method language.
- Embedding a browser runtime or using a web charting framework as the primary renderer.
- Requiring Python, Node.js, or a server process at runtime.
- Requiring GPU rendering for offscreen correctness.
- Recreating every historical platform-specific UI quirk where it conflicts with modern OS behavior.

---

## 2. Source basis, assumptions, and verification boundaries

This specification consolidates six supplied architecture proposals: `claude.md`, `gpt.md`, `gemini.md`, `meta.md`, `grok.md`, and `mistral.md`.

The proposals strongly converge on the following decisions:

- C++ as the implementation language, using the official 4D Plugin SDK and the existing template.
- A UI-free retained document/core layer separated from the 4D adapter and GUI shell.
- Skia as the primary graphics and export engine.
- A bespoke chart layout/geometry engine rather than an off-the-shelf chart library as the compatibility core.
- Explicit separation between thread-safe offscreen operations and main-thread GUI operations.
- A modern native-hosted UI, with Qt 6 and a smaller Dear ImGui/native-shell approach as the main alternatives.
- A custom 2.5D projector as the initial route for legacy 3D chart types, with VTK reserved for a later true-3D requirement.

The proposals also report that the 2004 Language Reference establishes the command families, area model, chart-type codes, event/error concepts, and data-binding model. Some proposals state that the 2003 User Reference screenshots could not be fully extracted in their research session. Therefore, detailed legacy UI behavior must be checked against the actual User Reference pages before final visual acceptance. Do not invent undocumented behavior to fill this gap.

**Important implementation rule:** the original manuals, not this architecture document, are the final authority for exact command signatures, parameter types, defaults, return values, error numbers, and event codes. Before coding each command, create a machine-readable command definition from the manual. This specification defines architecture and implementation behavior around that contract; it does not authorize silently changing an undocumented signature.

---

## 3. Technology decisions

### 3.1 Required baseline

| Concern | Decision | Rationale |
|---|---|---|
| Language | C++20 | Direct fit for the SDK's C ABI, mature cross-platform native tooling, modern ownership/concurrency |
| Host integration | Official 4D Plugin SDK | Correct command dispatch, area lifecycle, events, and host integration |
| Build | CMake through `miyako/4d-plugin-template` | Reuse existing SDK submodule, build pipeline, signing, and packaging |
| Graphics | Skia | Unified raster/vector drawing, text, transforms, effects, PDF and image output |
| Chart layout | In-house compatibility engine | Exact control over legacy chart attributes, axes, labels, coordinates, and 3D types |
| Document model | In-house retained model | Required for selection/editing, persistence, object identity, and chart updates |
| UI shell | Decision gate: Qt 6 Widgets or lightweight native shell + Dear ImGui | Qt improves text input/accessibility; ImGui minimizes footprint and licensing complexity |
| Serialization | Versioned native document format | Stable persistence independent of rendering backend |
| Testing | Unit, golden-image, host integration, cross-platform UI, stress/thread tests | Compatibility is semantic and visual, not just build success |

### 3.2 C++ and ABI boundary

The plug-in MUST expose the command entry points and data structures required by the 4D Plugin SDK. C++ implementation types MUST NOT leak through the SDK boundary.

- Use the SDK's expected C-compatible exported entry points and command registration conventions.
- Keep command handlers thin. They decode `PA_PluginParameters`, validate arguments, call the Core, and encode results/errors.
- Use explicit conversion functions between SDK values and Core values.
- Avoid passing C++ exceptions across the C ABI. Catch all exceptions at every exported command/event boundary and convert them to the documented plug-in error model.
- Use RAII internally for memory, locks, surfaces, file handles, and temporary resources.
- Do not assume that 4D-owned memory can be freed with the C++ allocator, or vice versa. Follow the SDK ownership contract exactly.

### 3.3 Graphics: Skia

Skia is the primary renderer and drawing abstraction.

Required uses:
- Raster surfaces for offscreen rendering and onscreen compositing.
- Vector paths, strokes, fills, gradients, patterns, clipping, transforms, and effects.
- Text drawing using Unicode-capable shaping and font fallback.
- PNG/JPEG encoding and decoding through supported codecs.
- PDF output for print-quality vector output.
- SVG input through Skia's SVG DOM where suitable.
- SVG output through a serializer over the retained document/geometry model; do not assume Skia's SVG input DOM is a complete SVG export solution.

Threading rule: a Skia surface/canvas/context is owned by one rendering execution context at a time. Do not share mutable GPU contexts or surfaces across worker threads. Independent offscreen jobs create their own surfaces and renderer state. Prefer CPU raster rendering as the deterministic baseline; GPU acceleration is an optional onscreen optimization.

### 3.4 GUI decision: Qt 6 versus Dear ImGui

The architecture MUST keep the GUI framework behind a replaceable shell interface. Select the production shell only after a native-area embedding spike on both macOS and Windows.

**Preferred default: Qt 6 Widgets**, subject to licensing and SDK embedding verification.

Advantages:
- Mature keyboard focus, text editing, IME composition, accessibility, dialogs, widgets, HiDPI, platform input, and dark-mode integration.
- Suitable for property panels, toolbars, menus, and text editing.
- Can host a custom Skia-backed canvas.

Conditions:
- Use only Qt modules whose licensing is compatible with the product distribution model.
- Do not depend on Qt Charts or Qt Graphs as the chart engine in a closed-source product unless the applicable commercial license is obtained. The chart engine is custom regardless.
- Prefer dynamic linking where required for LGPL compliance and ship the required notices/relinking materials.

**Alternative: Dear ImGui + platform input adapters.**

Advantages:
- Small footprint, permissive MIT license, straightforward embedding in a native child view.
- Useful for tool palettes, inspectors, and developer diagnostics.
- Immediate-mode UI is compatible with a retained document model in the Core.

Costs:
- More work for polished text editing, accessibility, dialogs, IME edge cases, and native platform behavior.
- The Core still MUST own all document state; the UI cannot be the source of truth.

**Fallback:** a small native shell using AppKit on macOS and Win32 on Windows. This maximizes native integration but duplicates platform-specific UI and interaction code. Use only if both Qt and ImGui fail the host embedding spike.

**Decision gate:** no full UI implementation begins until the team has proven:
1. The 4D SDK exposes a usable native area/window integration path on both platforms.
2. The selected shell can embed without breaking 4D focus, activation, resizing, repaint, and destruction.
3. Japanese IME composition works inside chart text editing.
4. HiDPI and light/dark appearance can be read reliably.
5. The distribution license is approved.

### 3.5 Libraries not selected as the compatibility core

- **Cairo:** viable lightweight alternative for PDF/SVG/raster output, but Skia provides a stronger unified feature set and text/rendering ecosystem.
- **Direct2D + CoreGraphics:** not the primary abstraction because it creates two rendering implementations and risks export inconsistency.
- **Qt Charts / Qt Graphs / QCustomPlot:** not the compatibility core because their attribute models and licensing do not align with the required legacy API.
- **ImPlot:** useful as a developer comparison tool or optional diagnostic plotter, not as the authoritative renderer.
- **Apache ECharts:** not selected because embedding a web runtime adds deployment and host-integration complexity.
- **VTK:** reserve for a future true-3D requirement; it is too heavy for the initial 2.5D legacy chart scope.

---

## 4. System architecture

### 4.1 Logical layers

The implementation MUST have four separable layers:

1. **4D Plug-in Adapter**
   - Owns the SDK boundary, command registration, argument conversion, host event routing, and error translation.
   - Knows about 4D SDK types and host execution context.
   - Does not implement chart layout or drawing algorithms.

2. **Core Document and Command Engine**
   - Owns areas, documents, objects, charts, attributes, data bindings, selection, undoable mutations, and persistence.
   - Pure C++ and independent of windows, widgets, and SDK handles.
   - Thread-safe for offscreen operations.

3. **Chart/Layout and Rendering Engine**
   - Converts chart data and attributes into layout geometry and renders through Skia.
   - Supports raster, PDF, and SVG output.
   - Does not call 4D APIs or GUI APIs.

4. **GUI Shell**
   - Owns native area integration, event loop, input, menus, toolbars, inspectors, text editing, selection handles, and view state.
   - Main-thread only.
   - Sends semantic commands to the Core and receives immutable snapshots/render results.

### 4.2 Architecture diagram

```text
4D methods / forms / worker methods
              |
       4D Plugin SDK
              |
       Plug-in Adapter
       - CT command table
       - argument/result codec
       - error translation
       - area/event bridge
          /          \
         /            \
  Offscreen path     Onscreen path
  worker-safe        main-thread only
       |                   |
       +------ Core -------+
              |
   Document / Object Model
   - areas and refnums
   - objects and attributes
   - charts and data bindings
   - selection and history
              |
      Chart Layout Engine
      - scales and ticks
      - axes and labels
      - legends and titles
      - series geometry
      - 2.5D projection
              |
        Skia Renderer
      - CPU raster / GPU
      - PNG / JPEG / PDF
      - SVG import/export
              |
       GUI Shell / 4D Area
```

### 4.3 Core isolation requirements

The Core MUST NOT:
- Include or call 4D Plugin SDK functions.
- Create or manipulate `NSView`, `HWND`, Qt widgets, or ImGui state.
- Assume a global current document or global current area.
- Store pointers to transient SDK parameter buffers.
- Depend on a specific display scale, OS appearance, or screen dimensions.
- Use global mutable state for rendering or document operations.

The Core MAY:
- Use standard C++ synchronization.
- Use immutable snapshots for rendering.
- Maintain thread-local caches where cache lifetime and invalidation are explicit.
- Use Skia types internally behind a renderer abstraction.

### 4.4 Command execution contexts

Every command MUST declare its execution context in the command registry:

- `OffscreenSafe`: may execute on a worker thread against an offscreen area.
- `UIThreadOnly`: requires the main/UI thread or a live onscreen area.
- `HostContextRequired`: requires a 4D host context, database selection, form, or field.
- `Either`: safe in both contexts subject to area-specific validation.

A command may be both `HostContextRequired` and `UIThreadOnly`. The registry must support multiple constraints, not a single boolean.

If a UI-only command is called from an unsupported thread:
- Do not silently execute it on the wrong thread.
- Return the compatibility error prescribed by the original contract where one exists.
- If no original error exists, use a documented clone-specific error and record it in the compatibility notes.
- Do not block a worker indefinitely waiting for the UI thread.

### 4.5 Areas and lifetime

Implement all three legacy area kinds:

1. **Form area:** a plug-in area embedded in a 4D form and identified by the SDK area/object name.
2. **Modeless external window:** opened through the 4D-supported external-window mechanism using the legacy `_4D Chart` area identity, subject to current SDK behavior.
3. **Offscreen area:** created by `CT New offscreen area`, with no window or host view dependency.

Maintain an area registry mapping the legacy area reference to an internal `AreaHandle`. A handle MUST include a generation value or equivalent stale-reference protection so a recycled integer cannot accidentally refer to a newly created area.

The special area value `-1` is the **default template area**:
- It stores default attributes/properties.
- Newly created areas inherit a snapshot of the template at creation time, unless the manual specifies a live-inheritance behavior for a particular property.
- Changing the template MUST NOT retroactively mutate existing areas unless the original manual explicitly says so.
- The template is not a normal renderable document unless the original API says otherwise.

Area destruction MUST invalidate all associated UI callbacks, renderer jobs, selections, and transient references. Late events must be discarded safely.

---

## 5. Document and object model

### 5.1 Retained document model

Use a retained-mode model. Every object exists independently of the current rendering pass.

Suggested hierarchy:

```text
Area
  Document
    Layer / Object collection
      DrawingObject
        TextObject
        LineObject
        RectangleObject
        OvalObject
        PolygonObject
        PictureObject
        ChartObject
          ChartData
          ChartOptions
          Axis / Scale
          Legend / Title
```

This hierarchy is conceptual; it may be implemented with tagged variants, component composition, or class polymorphism. Prefer value types and explicit ownership over deep inheritance.

### 5.2 Stable object identity

Every document object MUST have a stable internal 64-bit identifier. Do not use array indices or pointers as persistent object identity.

- IDs remain stable through move, resize, style changes, and reorder operations.
- Deletion invalidates the ID.
- Undo/redo restores the same logical ID when appropriate.
- IDs are serialized.
- The public legacy API continues to use the original object-reference convention. Translate legacy refs to internal IDs in the Adapter.
- Detect stale references and return the correct compatibility error.

### 5.3 Object geometry

Use logical document coordinates with floating-point precision. Keep geometry independent of screen pixels.

- Store positions and dimensions in a documented logical coordinate system.
- Preserve the original coordinate semantics and origin rules from the manual.
- Use 32-bit integer values at the command boundary where requested, but use `double` or 64-bit-safe fixed/rational calculations internally where precision and range require it.
- Define one canonical transform pipeline: document → object local → view → device pixels.
- HiDPI scaling belongs in the view/device transform, not in persisted object geometry.
- Avoid rounding until rasterization or API return conversion.

### 5.4 Object types and required behaviors

Implement the legacy object types and commands supported by the manual, including as applicable:

- Text
- Line
- Rectangle
- Oval
- Polygon (including array-to-polygon conversion)
- Picture
- Chart

Each object MUST support the relevant legacy operations:
- Create/draw/place.
- Select and deselect.
- Move and size.
- Align.
- Read and set attributes.
- Delete.
- Hit-test.
- Serialize/deserialize.
- Render to raster/vector outputs.

Do not assume every object supports every attribute. The command registry must encode per-object applicability and the original error behavior for unsupported attributes.

### 5.5 Attribute system

Represent attributes with typed values, not unvalidated string dictionaries.

Examples:
- Text: Unicode text, font family, legacy font number mapping, size, weight/style, alignment, color, rotation, paragraph/line spacing as supported.
- Line: color, width, dash pattern, cap, join, arrowheads, transparency.
- Fill: solid color, pattern, gradient, image/picture fill if supported by the manual.
- Geometry: bounds, rotation, scale, depth, z-order.
- Chart: chart type, axes, scales, series, legend, title, labels, grid lines, depth, 3D view, pie explosion, value formatting.

The compatibility layer must preserve legacy attribute names and parameter types. Modern-only properties may be added through a separate extension namespace or documented extension commands; do not overload legacy parameter meanings.

### 5.6 Selection and editing

The GUI shell must support:
- Single selection.
- Multi-selection where the legacy UI/API supports it.
- Marquee selection.
- Selection handles.
- Move and resize gestures.
- Keyboard navigation and delete.
- Double-click editing/activation.
- Context/menu command routing.
- Hit-testing with stable z-order semantics.

Selection state is view/editor state unless the legacy API explicitly exposes it as document state. It must not contaminate serialized document content unless required.

### 5.7 Undo and redo

The proposals establish an editable document model but do not define exact legacy undo semantics. Implement an internal command-based undo/redo system for the modern GUI:

- Every user edit is an atomic transaction.
- Compound operations (e.g. align selected objects) are one undo step.
- Data refreshes are not undoable unless they alter user-authored chart configuration.
- Undo/redo must preserve stable object IDs.
- Legacy CT commands need not expose undo unless the manual specifies it.

---

## 6. Chart data model and binding

### 6.1 Data sources

The engine MUST support the source categories established by the legacy programming model:

- Arrays supplied by 4D methods.
- Current database selection / records.
- Table and field references.
- Chart data supplied through the legacy chart-data commands.
- Picture-based chart data where the original chart type/model calls for it.

Keep data acquisition separate from chart layout. The Adapter obtains host data through the SDK and converts it to immutable Core data snapshots.

### 6.2 Data types

Support the legacy data categories identified in the proposals:
- Alphanumeric
- Text
- Numeric
- Integer
- Longint
- Date
- Time
- Boolean

The internal data model must preserve type information rather than flatten everything to strings or doubles. Define explicit conversion rules for axis category values, numeric values, nulls, empty strings, dates, times, booleans, and invalid values.

Use 64-bit-safe internal numeric storage. Keep 32-bit integer semantics at the public command boundary where required by the modernization brief.

### 6.3 Data series

A chart data snapshot should contain:
- Series identity and display name.
- Ordered category/domain values.
- Ordered numeric/value samples.
- Source type and source metadata.
- Missing/null-value markers.
- Optional per-point labels and styles where the legacy model permits.
- A monotonically increasing data version.

The data model must support unequal series lengths and missing values according to the original command semantics. Do not silently pad or truncate without a documented rule.

### 6.4 Refresh and invalidation

- Data refresh MUST be distinct from layout and rendering.
- A data update creates a new immutable data snapshot/version.
- Chart layout caches are invalidated when data or relevant attributes change.
- Render caches are invalidated when layout, style, viewport, or device scale changes.
- Avoid holding 4D database cursors or SDK-owned buffers in the Core.
- For database-bound charts, refresh through a host-aware adapter operation on the permitted host thread/context.

### 6.5 Determinism

Given identical document state, data snapshot, fonts, and rendering configuration, the CPU renderer SHOULD produce deterministic output on the same platform/build. Golden-image tests must allow controlled platform-specific text differences where font rasterization differs.

---

## 7. Chart types and chart layout engine

### 7.1 Required chart type codes

The supplied proposals identify the following integer codes from the 2004 Language Reference. These values MUST be verified against the actual manual during API inventory and then treated as stable compatibility constants:

| Code | Chart type |
|---:|---|
| 1 | Area |
| 2 | Column |
| 3 | Picture |
| 4 | Line |
| 5 | Scatter |
| 6 | Pie |
| 7 | Polar |
| 8 | 2D XY |
| 100 | 3D Column |
| 101 | 3D Line |
| 102 | 3D Area |
| 103 | 3D Surface |
| 104 | 3D Triangle |
| 105 | 3D Spike |

A Picture chart type is not an ordinary chart image export; it represents a picture used as chart data/source according to the original model. Confirm exact semantics in the manual.

### 7.2 Custom chart engine requirement

The chart engine MUST be custom. It must expose a layout model precise enough to implement:
- Axis attributes.
- Axis labels and label attributes.
- Numeric/real scales.
- Date scales on supported axes.
- Titles and title attributes.
- Legend visibility, positioning, and explicit legend text.
- Grid-line visibility and style.
- Value attributes and formatting.
- Chart depth.
- 3D view angles.
- Pie-slice explosion.
- Chart coordinate queries and hit-testing.
- Per-chart line, fill, and text attributes.

Do not use an external chart library as the authoritative layout or rendering model. Third-party chart packages may be used in tests or internal comparison tools only.

### 7.3 Chart pipeline

1. **Resolve data:** acquire and normalize the data snapshot.
2. **Resolve options:** merge chart defaults, area template defaults, chart-specific settings, and any per-series/per-point overrides according to documented precedence.
3. **Compute plot region:** reserve space for title, legend, axis labels, and margins.
4. **Compute scales:** determine domains, ranges, tick values, date/time tick intervals, and category placement.
5. **Lay out labels:** measure text with the selected font configuration; avoid collisions deterministically.
6. **Generate geometry:** create paths, bars, points, slices, surfaces, and 3D projected faces.
7. **Generate hit regions:** associate geometric regions with chart elements and legacy coordinate query semantics.
8. **Render:** issue Skia draw operations in a stable z-order.
9. **Export or present:** raster surface, PDF, SVG, or onscreen composition.

The layout engine should return a `ChartLayout` structure containing plot bounds, axis transforms, ticks, labels, legend bounds, series geometry, hit regions, and diagnostics. Rendering consumes this layout; it should not recompute chart semantics.

### 7.4 Axes and scales

Implement separate scale strategies:
- Category/ordinal.
- Linear numeric.
- Date/time.
- Any additional scale types explicitly documented by the original manual.

Requirements:
- Explicit min/max and automatic range behavior.
- Tick interval calculation.
- Label formatting.
- Reversed axis if supported.
- Grid-line generation.
- Axis title and label positioning.
- Stable behavior for empty, constant, and all-negative datasets.
- Date-scale calendar-aware tick generation, not fixed-second approximations where calendar intervals are required.

### 7.5 Chart geometry

Implement each chart type as a separate geometry strategy over shared scale/layout primitives. Ensure consistent support for:
- Line joins and clipping.
- Missing data gaps.
- Bar/column grouping and stacking only where the original command model supports it.
- Pie angle allocation, labels, and exploded slices.
- Scatter marker placement.
- Polar coordinate conversion.
- Surface triangulation/interpolation rules for 3D surface charts.
- Chart coordinate query results that map back to the correct data element.

The exact defaults, grouping rules, interpolation, and null behavior must be derived from the original manual and recorded in compatibility tests.

### 7.6 3D chart types: 2.5D first

Implement the legacy 3D family initially as a software 2.5D projector:
- Build a simple 3D bar/grid/mesh representation from chart data.
- Apply the legacy depth parameters.
- Apply the legacy 3D view angles.
- Project orthographically by default unless the manual indicates otherwise.
- Depth-sort faces using a painter's algorithm for the simple geometries.
- Emit vector paths to Skia so the same chart can export to PDF/SVG where possible.
- Keep shading and gradients deterministic.

This is preferred over introducing a full 3D runtime because the classic chart geometries are constrained and the same geometry can be exported through the 2D renderer.

**VTK escalation condition:** adopt VTK only if acceptance requirements demand true 3D lighting, complex surfaces, advanced camera controls, or geometry that cannot be represented faithfully by the custom projector. This is a separate architecture decision because it introduces GPU context, export, packaging, and thread-lifecycle complexity.

---

## 8. Rendering, images, and color

### 8.1 Coordinate and resolution model

- Persist geometry in logical document coordinates.
- Render at requested output dimensions/resolution.
- Apply device-pixel ratio only at the view/render target boundary.
- Use floating-point transforms and anti-aliased geometry.
- Do not bake screen DPI into saved geometry.
- Keep legacy coordinate conversion functions explicit and tested.

### 8.2 Image formats

Modern picture support MUST include:
- PNG: lossless raster, alpha transparency.
- JPEG: lossy raster, no alpha.
- PDF: vector document/print output where possible.
- SVG: vector picture input and output.

Requirements:
- Identify format from explicit metadata or reliable content sniffing; do not trust filename extension alone.
- Validate malformed/unsupported files and return a documented error.
- Enforce configurable resource limits for image dimensions, decoded memory, and embedded data size.
- Preserve alpha where the target format supports it.
- Define color profile behavior.
- Use Skia codecs for supported raster decoding/encoding.
- Use Skia PDF output for print/export.
- Use a safe SVG parser/input path and a serializer for SVG export.
- Keep picture objects as embedded resources or managed external references according to document persistence policy.

The original `CT PICTURE TO AREA` and `CT Area to picture` semantics must be mapped to modern formats without changing command intent. If the original command can accept/return a generic picture value, define a modern picture envelope that can carry MIME type, dimensions, color profile, and encoded bytes.

### 8.3 SVG export fidelity

Do not export SVG by rasterizing the entire document. Serialize document geometry as vector primitives wherever possible:
- Paths.
- Text (with documented font handling; optionally embed/outline where licensing permits).
- Gradients.
- Clipping paths.
- Transforms.
- Embedded raster images.

Unsupported filters may be rasterized locally as fallback, but the exporter must preserve vector content around them.

### 8.4 Color and appearance

- Use modern color values internally (RGBA plus color-space metadata).
- Support sRGB as the baseline and wide-gamut display paths where available.
- Keep legacy color-index conversion commands as compatibility shims over a documented palette.
- Preserve legacy color conversion behavior where required by the manual.
- Respect light/dark appearance in UI chrome and editor surfaces.
- Do not automatically invert chart colors or persisted object colors when the OS appearance changes. Theme-aware defaults may change for newly created objects; existing explicit colors remain unchanged.
- Define a default theme palette with adequate contrast in both appearances.

### 8.5 Fonts and Unicode

- Use Unicode end-to-end. UTF-8 is the preferred Core representation.
- Convert at the SDK boundary as required by 4D's string representation.
- Support supplementary Unicode code points and combining marks.
- Use HarfBuzz/ICU or the selected toolkit's shaping stack where necessary; test Skia's text stack and font-manager behavior on both platforms.
- Support font fallback for Japanese, CJK, emoji, and mixed-script text.
- Preserve legacy font-number commands through a mapping layer to platform font families.
- Font mapping must be configurable and deterministic enough for tests.
- Handle missing fonts gracefully and expose the resolved font family for diagnostics.

---

## 9. Modern GUI and interaction design

### 9.1 Visual direction

Create a contemporary chart/document editor inspired by the original 4D Chart interaction model, not a pixel-perfect recreation of old OS chrome.

- Crisp, high-definition canvas.
- Clear separation between document canvas and editing controls.
- Light and dark appearance.
- Scalable controls and readable typography.
- Minimal visual clutter; chart content remains dominant.
- Consistent cross-platform command behavior.
- Tool palettes, properties/inspector controls, menus, and editing affordances should be verified against the actual 2003 User Reference screenshots.

### 9.2 UI areas

The GUI should support:
- Canvas/editor surface.
- Tool palette or toolbar.
- Object/chart property inspector.
- Context menus.
- Chart-specific editing controls.
- Text editing overlay.
- Optional rulers/guides if supported by the original UI or approved as modern additions.
- Zoom and scroll controls.
- Selection handles and status/feedback area.

The UI framework is a shell. All persistent chart/document state remains in the Core.

### 9.3 Pointer and keyboard behavior

Support:
- Mouse down/up/move.
- Double-click.
- Context click/right click.
- Wheel and high-resolution trackpad scrolling.
- Keyboard navigation and shortcuts.
- Drag selection and marquee.
- Drag handles for resize.
- Object movement.
- Multi-selection operations where supported.
- Zoom and pan.
- Touch input where the host and platform provide it.
- Pinch zoom and pan gestures as modern enhancements.

Map modern input to the legacy event vocabulary when an equivalent exists. Do not invent legacy event codes. New gesture notifications may be exposed as documented extensions.

### 9.4 IME and text entry

Japanese and other IME/front-end processor support is a release-critical requirement.

- Use native text input integration through Qt or platform APIs.
- Support pre-edit/composition text, candidate selection, commit, cancellation, and caret movement.
- Do not treat composition updates as committed document edits.
- Preserve Unicode text exactly.
- Ensure keyboard focus transfers correctly between the canvas, text editor, inspector, and 4D host.
- Test Japanese Hiragana/Katakana/Kanji composition on macOS and Windows, including conversion candidate UI and mixed Latin/CJK input.

### 9.5 Light/dark mode and HiDPI

- Follow system appearance by default.
- Allow explicit app/editor theme override if approved.
- Keep document colors separate from UI theme colors.
- Query display scale and update render target size without changing logical document geometry.
- Test 100%, 125%, 150%, 200%, Retina, and mixed-DPI monitor scenarios.
- Recreate raster caches when scale changes; do not resample stale low-resolution canvas bitmaps for crisp display.

### 9.6 Accessibility

Accessibility is a product requirement, not a late polish task:
- Keyboard-accessible menus, toolbars, inspectors, and text fields.
- Screen-reader labels for controls and object summaries where supported by the chosen shell.
- Visible focus indicators.
- Sufficient contrast.
- Avoid color-only status encoding.
- Ensure common object operations are available without drag-only interaction.

---

## 10. Events, commands, and compatibility layer

### 10.1 Command registry

Create a single source of truth for the public API. Each command entry must include:

- Exact legacy command name.
- Public command identifier/code.
- Exact parameter order and data types.
- Input/output direction.
- Optional/default parameters.
- Area argument position and semantics.
- Supported area kinds.
- Execution context requirements.
- Object types supported.
- Return value behavior.
- Error conditions and error code.
- Unicode conversion behavior.
- 32-bit boundary behavior.
- Manual page/section reference.
- Implementation status and test IDs.

Generate or validate command dispatch tables from this registry where feasible. The registry must be reviewed against the complete Language Reference before implementation is considered API-complete.

### 10.2 Command families

The proposals identify these major themes:

1. **Area Control:** `CT DO COMMAND`, `CT ON EVENT`, `CT EVENT FILTER`, `CT EXPERT MODE`, `CT SET ENTERABLE`, `CT SET DISPLAY`, `CT SET PROPERTIES`, `CT SET AREA PROPERTY`.
2. **Objects:** drawing text/line/rectangle/oval, array-to-polygon, place picture, text/line/fill attributes, select, move, size, align.
3. **Area/document:** new offscreen area, picture-to-area, area-to-picture, open/save document.
4. **Chart:** arrays/selection/data, set chart type, axis/label/title/legend/scale attributes, depth, 3D view, explode pie, chart coordinates.
5. **Printing:** `CT PRINT`, `CT PRINT MERGE`.
6. **Utilities:** color conversion, font name/number, clipboard picture.
7. **Control/error codes:** command codes, error codes, parameter codes, `CT Error`, and error handler behavior.

This is a family-level inventory, not a substitute for the complete command list. All commands in the original manual must be inventoried and implemented or explicitly marked unsupported with rationale.

### 10.3 Parameter conversion and numeric modernization

- Public integer values use the agreed 32-bit contract.
- Internal counters, object IDs, buffer sizes, offsets, and calculations use 64-bit-safe types where needed.
- Validate overflow and range at the adapter boundary.
- Never silently truncate a value to 16 bits.
- For legacy enumerations, preserve the original numeric codes.
- Preserve the original parameter order even when modern internal structures differ.

### 10.4 Unicode compatibility

- All public text-bearing parameters accept Unicode according to the modernized 4D SDK representation.
- Normalize only where the API explicitly requires normalization; otherwise preserve user text.
- Never perform lossy ASCII conversion.
- Keep embedded NUL and invalid encoding handling explicit.
- Round-trip tests must include Japanese, accented Latin, combining marks, emoji, and supplementary-plane characters.

### 10.5 Error model

Preserve the original error behavior:
- `CT Error` polling.
- Installable `CT ON ERROR` callback.
- `-32000` sentinel in returned parameters where specified.
- Original error codes and meanings.
- Correct clearing/retention semantics for the last error, as specified in the manual.

Internally use structured errors:
- Stable internal error category.
- Legacy error code mapping.
- Command name and parameter index.
- Optional diagnostic detail for logs.
- Thread/context information.

Do not expose internal exception text as the public compatibility error unless the API explicitly allows it. Avoid changing legacy error numbers to make implementation easier.

### 10.6 Event model

`CT ON EVENT (method)` and `CT EVENT FILTER` are compatibility-critical. The event bridge must deliver the original callback argument vocabulary (area, event code, table, field) and preserve event filtering semantics.

The proposals identify event categories including:
- Area creation, deletion, activation.
- Object creation and deletion.
- Object move, resize, reshape.
- Selection change.
- Double-click.
- Command-click.

The exact numeric event codes, callback ordering, and filter semantics must be taken from the manual. The adapter must not synthesize callbacks during document mutations that the original implementation would not report.

Event delivery requirements:
- Onscreen UI events are delivered on the main/UI thread.
- Offscreen operations must not invoke UI callbacks unless the original contract explicitly specifies an event.
- Do not call back into 4D while holding Core document locks.
- Queue immutable event payloads, release locks, then dispatch.
- Prevent re-entrant event loops or document mutation recursion; define and test reentrancy policy.
- On area destruction, unregister callbacks and discard queued events safely.

### 10.7 Menus and commands

The GUI shell must route menu/command actions through the compatibility layer:
- `CT DO COMMAND`.
- `CT ON MENU`.
- `CT MENU STATUS`.
- Expert mode and enterable/display properties.

The exact command/menu IDs and enabled-state rules must match the manual. Modern UI controls should invoke the same semantic operations as the legacy command route, avoiding two divergent implementations.

---

## 11. Threading and concurrency

### 11.1 Two execution domains

**Offscreen domain — thread-safe**
- Offscreen area creation and destruction.
- Drawing object creation and attribute changes.
- Chart construction and data updates from already-acquired snapshots.
- Layout and CPU raster rendering.
- Image encoding/decoding where the selected codec is safe per instance.
- Document serialization and deserialization.
- PDF/SVG/PNG/JPEG export.

**UI domain — main-thread only**
- Form area and modeless window lifecycle.
- Native view/widget access.
- Input event handling.
- Focus and activation.
- Text editing and IME.
- Menu/dialog interactions.
- Printing UI and host print callbacks where SDK requires UI context.
- 4D area callbacks and host method invocation.

**Host-context domain**
- Reading database selections/fields.
- Resolving 4D table/field references.
- Host-owned picture conversion and clipboard access.
- Any operation whose SDK contract requires the host's main thread or a valid process/context.

A database-bound command is not automatically safe merely because the Core is thread-safe. Host data must first be acquired through the SDK in a permitted context and copied into Core-owned values.

### 11.2 Synchronization model

Prefer immutable snapshots and short-lived locks:
- Mutations occur through Core commands/transactions.
- Rendering reads a consistent immutable snapshot.
- A render job never holds a document mutex for the duration of rasterization.
- Each worker owns its own Skia surface/canvas.
- GPU contexts are not shared across worker threads unless Skia explicitly documents the chosen sharing model and the implementation has dedicated synchronization.
- Avoid a single global render lock.
- Use per-document or per-area synchronization where required.

### 11.3 No lock inversion or callback under lock

- Never invoke SDK callbacks, UI callbacks, or user 4D methods while holding Core locks.
- Define lock ordering for registry, document, resource, and cache locks.
- Use debug assertions and stress tests to detect lock-order violations.
- Avoid blocking the UI thread waiting for worker jobs that themselves require UI-thread work.

### 11.4 Shutdown

Shutdown order:
1. Stop accepting new commands.
2. Mark areas/documents as closing.
3. Detach UI callbacks and native views on the UI thread.
4. Cancel or drain render/export jobs according to ownership rules.
5. Release document/resource state.
6. Destroy Skia contexts/surfaces on their owning threads.
7. Unregister SDK resources and finish plug-in teardown.

---

## 12. Persistence and document formats

### 12.1 Native format

Define a versioned native document format independent of Skia's internal object serialization. Recommended structure:
- Header with magic bytes, format version, feature flags.
- Document metadata and logical dimensions.
- Object table with stable IDs and z-order.
- Typed object attributes.
- Chart definitions and data-binding metadata.
- Embedded image/resource table.
- Optional thumbnails/previews.
- Checksums or integrity metadata where appropriate.

A JSON-based debug representation MAY be provided for diagnostics, but production persistence should support efficient binary or structured serialization with explicit versioning.

### 12.2 Versioning and migration

- Every saved file has a schema version.
- Migrations are deterministic and testable.
- Unknown optional fields should be preserved when feasible.
- Unknown required features must fail with a clear error, not silently discard content.
- Corrupt files must not partially overwrite an existing document.
- Saving should be atomic (temporary file + replace/rename where supported).

### 12.3 Legacy document compatibility

The proposals identify `CT OPEN/SAVE DOCUMENT` and picture-to-area/area-to-picture operations but do not establish whether the original binary 4D Chart document format must be read or written.

Therefore:
- **Release 1 requirement:** implement the modern versioned format and the documented modern picture interchange.
- **Compatibility investigation:** determine whether existing deployed applications depend on stored legacy 4D Chart documents.
- If legacy binary import is required, implement a dedicated importer/converter with fixtures from real legacy files.
- Do not claim binary compatibility until real-world samples and round-trip tests pass.

---

## 13. Printing and export

### 13.1 Export targets

Required:
- PNG.
- JPEG.
- PDF.
- SVG.

Printing should use the same document/layout engine as screen rendering. Do not create a separate print-only chart implementation.

### 13.2 Print pipeline

- Resolve the target page size and printable region.
- Apply print scale and margins without mutating document geometry.
- Render vectors to PDF where possible.
- Rasterize only unsupported effects or embedded raster content.
- Support print merge behavior as defined by the original `CT PRINT MERGE` command.
- Route host print UI and callbacks through the SDK's required UI thread.
- Ensure export works for offscreen documents without opening a window.

### 13.3 Output correctness

Test:
- Text clipping and font substitution.
- Line widths at print scale.
- Transparency and gradients.
- SVG transforms and clipping.
- Large page sizes.
- Multi-page behavior if supported by the original command.
- Correct alpha handling for PNG.
- JPEG background compositing behavior.

---

## 14. Performance and reliability requirements

These are initial engineering targets, to be calibrated with the first spikes and representative workloads:

- Offscreen document operations must not require a GUI event loop.
- Rendering a typical 1000 × 700 logical-pixel chart should complete within 100 ms on a current developer workstation for a moderate dataset (target, not hard compatibility guarantee).
- UI interaction should target 60 fps for ordinary documents and remain responsive during expensive exports.
- Export jobs should be cancellable where the API permits.
- Large datasets must not cause quadratic layout behavior.
- Avoid unbounded caches; define cache size limits and eviction.
- Large images and documents must be guarded by configurable memory limits.
- A malformed input file must not crash the host 4D process.
- All command handlers must be exception-safe.
- Repeated create/destroy cycles must not leak native handles, Skia resources, or SDK allocations.

Performance optimization must not compromise deterministic command semantics or chart geometry.

---

## 15. Build, packaging, and deployment

### 15.1 Build system

Use the existing `miyako/4d-plugin-template` and its CMake/CI structure as the foundation.

- Keep the 4D Plugin SDK as the template's configured submodule/dependency.
- Follow the template's target naming, plugin bundle layout, and release pipeline.
- Do not fork the pipeline unless a verified requirement demands it.
- Separate unsigned developer builds/checks from signed release builds.
- Keep dependency versions pinned and reproducible.

### 15.2 Platform targets

**macOS**
- Build arm64 and x86_64 as required by the supported 4D host versions; universal packaging is preferred if supported by the host/toolchain.
- Sign and notarize release artifacts.
- Verify hardened runtime and entitlements required by the plug-in and embedded dependencies.
- Test on supported macOS versions and Apple Silicon/Intel as applicable.

**Windows**
- Build the architectures supported by the target 4D host (confirm x64 requirements).
- Sign release artifacts.
- Verify DLL dependency discovery and runtime deployment.
- Test on supported Windows versions and mixed-DPI displays.

### 15.3 Dependency and license inventory

Maintain a `THIRD_PARTY_NOTICES` and dependency manifest containing:
- Library and exact version/commit.
- License.
- Static/dynamic linkage mode.
- Required notices/source offer/relinking obligations.
- Platform-specific binary provenance.

The Qt licensing decision must be resolved before release. Skia and all transitive dependencies must also be audited at the actual pinned revision.

---

## 16. Testing and acceptance

### 16.1 API compatibility tests

For every command:
- Validate command registration and lookup.
- Validate parameter count, order, and types.
- Validate defaults and optional parameters.
- Validate return values.
- Validate area reference semantics.
- Validate error codes and sentinel behavior.
- Validate Unicode and 32-bit values.
- Validate supported and unsupported contexts.
- Validate event side effects.

Build a test matrix directly from the command registry. A command is not complete because it compiles; it is complete only when its contract tests pass.

### 16.2 Golden-image tests

Create canonical fixtures for:
- Every 2D chart type.
- Every 3D chart type.
- Text, line, rectangle, oval, polygon, picture objects.
- Axis/label/title/legend variations.
- Gradients, patterns, transparency, line styles.
- Long/mixed-script Unicode labels.
- Empty, sparse, negative, constant, and large data.
- Light/dark UI chrome.
- Multiple output scales and PDF/SVG exports.

Use image diffs with controlled tolerances. Separate geometry regressions from platform font rasterization differences where possible.

### 16.3 Thread-safety tests

- Run offscreen creation, mutation, rendering, and export from multiple worker threads.
- Verify no shared Skia surface/context use.
- Stress simultaneous independent documents.
- Stress document snapshot rendering during mutations.
- Run ThreadSanitizer where supported.
- Verify UI-only commands fail or marshal according to the defined contract.
- Verify no callbacks occur under locks.

### 16.4 Host integration tests

In real 4D projects, verify:
- Form plug-in area lifecycle.
- Modeless external window lifecycle.
- Offscreen area use from worker methods.
- `area = -1` defaults.
- Host event routing.
- Method callbacks and error handlers.
- Database selection/field data sources.
- Clipboard and printing.
- Plugin unload/reload.
- Form close while render jobs are active.

### 16.5 UI and input tests

- Japanese IME on macOS and Windows.
- Keyboard focus transfer between 4D and plug-in.
- Double-click and context click.
- High-resolution trackpad wheel.
- Touch/gesture mapping where available.
- HiDPI and mixed-DPI.
- Light/dark changes while a document is open.
- Accessibility and keyboard-only workflows.

### 16.6 Release acceptance criteria

Release 1 is acceptable when:
1. All commands in the agreed Release 1 command inventory are implemented with contract tests.
2. All three area kinds work.
3. The default area template behavior is correct.
4. Offscreen operations pass multithreaded stress tests.
5. Onscreen UI is stable and main-thread constrained.
6. All required 2D chart types render and export correctly.
7. All legacy 3D chart types render through the 2.5D projector or have an explicitly approved deferral.
8. PNG/JPEG/PDF/SVG paths pass round-trip and visual tests.
9. Unicode/IME tests pass, including Japanese composition.
10. Error and event behavior matches the manual for the implemented commands.
11. macOS and Windows release artifacts build, sign, and load in the target 4D versions.
12. Dependency licensing and notices are approved.

---

## 17. Implementation roadmap

### Phase 0 — Contract extraction and risk retirement

Deliverables:
- Complete command inventory from the 2004 Language Reference.
- Parameter/type/default/return/error/event registry.
- Area lifecycle/state diagram.
- Event code and error code tables.
- Legacy chart type/attribute matrix.
- User Reference screenshot review and interaction notes.
- Current SDK/template revision pinned and documented.
- Qt/ImGui/native embedding and licensing decision.

Exit criteria:
- Every public command is classified by feature family and execution context.
- Unresolved manual ambiguities are recorded as explicit questions.
- The native area integration path is proven on both platforms.

### Phase 1 — Core vertical slice

Implement a small but end-to-end vertical slice:
- `CT New offscreen area`.
- `CT Draw rectangle`.
- `CT SET CHART TYPE`.
- `CT Chart arrays`.
- `CT Area to picture`.

This is the proposed initial spike, not the complete Release 1 API. It must prove:
- SDK dispatch.
- Offscreen area registry.
- Retained document model.
- Chart data normalization.
- Skia raster rendering.
- PNG/JPEG picture encoding.
- Worker-thread operation.
- Correct error propagation.

Deliverable: working 4D sample project plus automated tests.

### Phase 2 — Core object and persistence engine

- Complete object types and object attributes.
- Stable object IDs.
- Selection/document operations in the Core.
- Native file serialization and migration framework.
- Picture import/export.
- Command registry and compatibility harness.

### Phase 3 — 2D chart engine

- Chart layout pipeline.
- Axes, scales, ticks, labels.
- Titles and legends.
- All 2D chart geometry strategies.
- Chart coordinate queries and hit testing.
- Golden-image suite.

### Phase 4 — UI shell

- Native area embedding.
- Canvas presentation.
- Selection and editing.
- Toolbars/menus/inspector.
- IME-safe text editing.
- HiDPI/light/dark behavior.
- Main-thread event bridge.

### Phase 5 — 3D charts, print, and export

- 2.5D projector for 3D chart family.
- Depth and view angle compatibility.
- PDF/SVG output.
- Print and print-merge behavior.
- Export conformance suite.

### Phase 6 — Full command coverage and hardening

- Implement remaining commands by manual theme.
- Database-bound data sources.
- Clipboard, color/font utilities.
- Event/error parity.
- Performance, security, stress, and lifecycle testing.
- Signing, notarization, packaging, and documentation.

### Phase 7 — Compatibility release

- Run sample legacy projects.
- Validate migration requirements using real stored documents.
- Publish command compatibility matrix.
- Publish known differences and extension behavior.
- Freeze API and document format for the first stable release.

---

## 18. Repository structure proposal

```text
/
  CMakeLists.txt
  cmake/
  plugin/
    entry/
    commands/
    parameter_codec/
    area_adapter/
    event_bridge/
    error_bridge/
  core/
    area/
    document/
    objects/
    attributes/
    commands/
    selection/
    history/
    serialization/
    data/
  chart/
    model/
    scales/
    layout/
    geometry/
    projection3d/
    hit_testing/
  render/
    skia/
    raster/
    pdf/
    svg/
    image_codec/
    text/
  ui/
    shell/
    canvas/
    tools/
    inspector/
    text_edit/
    input/
    theme/
  platform/
    macos/
    windows/
  tests/
    unit/
    api_contract/
    golden/
    integration_4d/
    concurrency/
    fixtures/
  samples/
    4d_project/
    methods/
  docs/
    command_matrix.csv
    compatibility.md
    architecture.md
    decisions/
  third_party/
```

The exact directory names may change, but the dependency direction must remain: SDK Adapter → Core; UI → Core; Chart/Render → Core data structures. Core must not depend on SDK or UI.

---

## 19. Required engineering artifacts

The developer team must maintain these artifacts from the beginning:

1. **Command Matrix:** all legacy commands, signatures, parameters, defaults, errors, event effects, execution contexts, status.
2. **Compatibility Matrix:** original behavior, clone behavior, intentional modernization, known differences, test references.
3. **Area Lifecycle Specification:** creation, inheritance, activation, close, disposal, stale-ref handling.
4. **Event and Error Tables:** exact numeric values and callback semantics from the manual.
5. **Chart Attribute Matrix:** chart type × supported attributes × defaults × rendering behavior.
6. **Data Conversion Specification:** 4D values to Core values, including dates, times, nulls, booleans, text, and numeric precision.
7. **Document Format Specification:** schema, versioning, resource storage, migration.
8. **UI Interaction Specification:** derived from User Reference screenshots and modernized input requirements.
9. **Dependency/License Manifest:** pinned versions, licenses, linkage, notices.
10. **Test Plan:** API contract, golden image, concurrency, host integration, UI/IME, packaging.

---

## 20. Open decisions that require owner approval

These are real decisions, not details to be guessed by the implementation team:

1. **GUI framework and license:** Qt 6 LGPL dynamic deployment, commercial Qt, Dear ImGui, or native shell.
2. **Native area embedding:** exact current SDK mechanism and whether drawing must be synchronous or may use a layer-backed surface.
3. **Legacy file compatibility:** whether the clone must read existing binary 4D Chart documents or only provide a new format plus modern picture interchange.
4. **3D fidelity:** whether 2.5D legacy-style geometry is sufficient or true 3D is required.
5. **Release command scope:** whether Release 1 must implement every command in the manual or a prioritized subset.
6. **User Reference fidelity:** which original palettes, rulers, dialogs, and editing workflows are mandatory versus modernized.
7. **Supported 4D versions and architectures:** exact macOS/Windows/4D host version matrix.
8. **Color management:** sRGB-only baseline versus wide-gamut/P3 document support.
9. **Font embedding:** whether PDF/SVG output may embed fonts or must rely on system fonts/outlined text.

No unresolved decision should be hidden inside implementation code. Record decisions in short Architecture Decision Records (ADRs).

---

## 21. Definition of done

A feature is done only when:
- Its public command signature and behavior are traceable to the manual.
- It has a command-registry entry and compatibility test.
- It obeys execution-context rules.
- It uses Core-owned data and does not retain transient SDK memory.
- It handles Unicode and 32-bit boundary values correctly where relevant.
- It reports errors through the compatibility error model.
- It emits only the correct legacy events.
- It is covered by unit and integration tests.
- Its visual output is covered by golden-image or export tests where applicable.
- It works on both supported platforms or has an explicitly documented platform limitation.
- It does not introduce a dependency/license violation.

---

## 22. Final technical recommendation

Build a **C++20 retained document and chart engine**, hosted as a native 4D plug-in using the official 4D Plugin SDK and the `miyako/4d-plugin-template` pipeline. Render through **Skia**. Implement the legacy chart layout and geometry yourself. Keep the Core free of UI and SDK dependencies. Use independent per-thread offscreen rendering contexts and confine all onscreen UI/host-area interaction to the main thread. Begin with a small offscreen vertical slice, prove native area embedding and Japanese IME support, then expand command coverage systematically from the manual.

Use Qt 6 Widgets as the preferred GUI shell only after a successful embedding and licensing spike; retain Dear ImGui or a small native shell as alternatives. Start legacy 3D chart support with a custom 2.5D projector. Introduce VTK only if the acceptance target proves that true 3D is necessary.

The key success criterion is not merely that the new plug-in draws attractive charts. It is that existing 4D methods can continue to reason about areas, objects, chart attributes, errors, events, and picture conversion through a stable `CT` command interface, while the implementation underneath is Unicode-native, high-DPI, cross-platform, thread-safe for offscreen work, and maintainable.

---

## Appendix A — Source proposal reconciliation

| Topic | Consolidated decision | Notes |
|---|---|---|
| Language | C++20 | All proposals converge on C/C++ due to SDK ABI |
| Build | Existing template + CMake | Avoid a second build/release system |
| Renderer | Skia | Strong consensus |
| Chart engine | Custom | Required for attribute-level API fidelity |
| GUI | Qt 6 preferred after spike; ImGui/native alternatives | Proposals differ; decision depends on licensing, embedding, IME/accessibility |
| 3D | Custom 2.5D first; VTK only if required | Keeps shared Skia export path |
| Threading | Offscreen safe; UI main-thread only | Core must isolate host-dependent operations |
| Persistence | New versioned format; legacy binary compatibility undecided | Requires real legacy files to validate |
| Unicode | UTF-8 Core, explicit SDK conversion | No ASCII truncation |
| Integers | 32-bit public contract, 64-bit-safe internals | No 16-bit truncation |
| Images | PNG/JPEG/PDF/SVG | PICT replaced by modern representations |

## Appendix B — Primary references named in the proposals

- 4D Plugin SDK: https://github.com/4d/4D-Plugin-SDK
- 4D Plugin SDK documentation: https://developer.4d.com/4D-Plugin-SDK/
- `miyako/4d-plugin-template`: https://github.com/miyako/4d-plugin-template
- Skia API documentation: https://skia.org/docs/user/api/
- Skia PDF backend: https://skia.org/docs/user/sample/pdf/
- Skia SVG DOM reference: https://api.skia.org/classSkSVGDOM.html
- Qt licensing: https://doc.qt.io/qt-6/licensing.html
- Dear ImGui: https://github.com/ocornut/imgui
- ImPlot: https://github.com/epezent/implot
- VTK: https://vtk.org/
- Apache ECharts: https://github.com/apache/echarts

**Verification note:** references are those cited or named in the supplied proposals. Pin exact library versions and re-check current SDK APIs, licensing terms, and deployment requirements before implementation.
