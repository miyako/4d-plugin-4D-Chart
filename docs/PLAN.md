# 4D Chart development plan and status

This plan maps [DESIGN.md](../DESIGN.md) to the implementation. It records what is done, what
evidence supports it, and which gates remain open. "Done" means implemented and tested at the
level named in the Evidence column, not more.

## Architecture as built

| Layer (DESIGN §3) | Location | Depends on |
|---|---|---|
| B. SDK adapter | `Chart/src/plugin/` (`Chart-4dplugin.cpp`, `Commands.cpp`, `PluginArea.cpp`, `Plugin.cpp`, `Host*.{cpp,mm}`) | 4D Plugin SDK, layers C–E |
| C. Interactive presentation | `Chart/src/ui/` (`Editor`, `ImGuiSkia`) | Dear ImGui 1.93.1, Skia |
| D. Chart core | `Chart/src/core/` (`Document`, `Api`, `Layout`, `Scene`, `Format`, `Json`, `Color`) | C++20 standard library only |
| E. Rendering and export | `Chart/src/render/SkiaRenderer` | Skia m144 (skia-pack, pinned by SHA-256) |

The core never includes SDK, ImGui or Skia headers; it builds and is tested without 4D.
Layout produces a renderer-independent `Scene`; Skia consumes it for the screen and for every
export format, so on-screen and exported output come from one drawing path.

## Phases (DESIGN §15)

| # | Phase | Status | Evidence |
|---|---|---|---|
| 1 | Audit original API and SDK | Done | `Chart/commands.json`: all 115 commands extracted from the 2004 Language Reference. 6 signatures are inferred because their pages are missing from the PDF itself (its own index shows "???"). SDK area events, drawing context and picture APIs audited against the pinned SDK headers. |
| 2 | Minimal plugin external area | Implemented | `%Chart` area: init/deinit, update, mouse, key, wheel, focus, edit commands, idle redraw. Not yet run in a 4D form (see gate G1). |
| 3 | Chart document model | Done | Native tests `objects_and_scopes`, `groups_and_arrangement`, `area_to_area`. |
| 4 | Core chart layout | Done | All 14 chart types; `layout_every_chart_type`, `render_every_type_to_png`. |
| 5 | Integrate Skia | Done | Universal static link; system-only imports; `export_all_formats`. |
| 6 | Integrate Dear ImGui | Implemented | Menu bar, chart and object toolbars, tooltips, rendered through Skia with the ImGui 1.92+ texture protocol. Needs a 4D form (G1). |
| 7 | Native text input adapters | Partial | Text objects are edited from 4D key events (committed Unicode characters, caret, selection, Backspace/Delete/arrows). Native `NSTextInputClient` / TSF adapters for marked text and candidate windows are not implemented (G3). |
| 8 | Editing and undo/redo | Done | Snapshot undo/redo in the core; `serialization_roundtrip_and_undo`, tool4d `test_objects`. |
| 9 | Legacy command compatibility | Done (2 unsupported) | 113 commands implemented; `CT PRINT` and `CT PRINT MERGE` return error 59. Matrix: [compatibility.md](compatibility.md). tool4d tests cover every command family. |
| 10 | Document persistence | Done | Versioned JSON (`com.4d.chart`, version 1); embedded in PNG `tEXt` and SVG `<metadata>` for picture round trips. |
| 11 | Image and document export | Done | PNG, JPEG, PDF, SVG via `CT SAVE DOCUMENT`, `CT Area to picture`, `CT Get chart picture`. |
| 12 | Remaining chart types and 3D | Done | 2.5D projection with rotation/elevation, walls, painter's ordering; 3D column, line, area, surface, triangle, spike. |
| 13 | Compatibility and performance testing | Ongoing | 19 native tests, link-closure check, 6 tool4d suites, concurrency test (8 threads). No legacy sample documents were available (DESIGN §11.2). |

## Proof-of-concept gates (DESIGN §14)

| POC | Status |
|---|---|
| 1 SDK external-area lifecycle | Implemented; **open** until exercised in a real 4D form on macOS and Windows (G1). |
| 2 Skia rendering inside 4D | Implemented (CGContext on macOS, HDC via `StretchDIBits` on Windows, backing scale from the context transform); **open** (G1). |
| 3 Dear ImGui integration | Implemented, one ImGui context per area; **open** (G1). |
| 4 Native Unicode text input | **Open** (G3). |
| 5 Thread-safe offscreen rendering | Done: per-area mutex, no global mutable chart state, `concurrent_offscreen_rendering` test. Commands are declared `threadSafe` except record, field, clipboard, file-dialog, printing and callback commands. Preemptive execution in compiled 4D is not yet exercised (G4). |
| 6 Export parity | Done: one `Scene` feeds raster and vector backends. |

## Open gates

| Gate | What is needed |
|---|---|
| G1 | Run the `%Chart` area in a 4D form on macOS (Retina and non-Retina) and Windows (100%/150%): drawing position, clipping, scale, mouse, keyboard, focus, edit menu, `CT ON EVENT`. tool4d is headless and cannot exercise it. |
| G2 | Windows build and staging: first evidence comes from the **Build and Test** run of PR #1. |
| G3 | IME: native `NSTextInputClient` (macOS) and TSF (Windows) adapters, as DESIGN §5.2 requires; the SDK exposes no marked-text events. |
| G4 | A compiled 4D project calling the thread-safe commands from preemptive workers. |
| G5 | Production signing. macOS needs the `release-signing` environment and Apple secrets. Windows Artifact Signing needs this repository enrolled in the central signing policy. The signed **Build** workflow is dispatched only with explicit authorization. |
| G6 | Printing (`CT PRINT`, `CT PRINT MERGE`), legacy binary document import (needs sample files), live field references in text objects. |

## Deliberate deviations

See the Notes column of [compatibility.md](compatibility.md). The main ones: the color longint is
`0x00RRGGBB`; the index palette is the classic Macintosh 256-color palette; pictures are PNG
(not PICT) with the document embedded; text styles apply per text object; field and expression
references are inserted as static text; areas are never shown as a button.
