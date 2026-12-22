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
| 1 | Audit original API and SDK | Done | `Chart/commands.json`: all 115 commands extracted from the 2004 Language Reference. The PDF lacks the pages of 5 commands (its own index shows "???"): `CT DO COMMAND`, `CT NEW DOCUMENT`, `CT SET REFNUM` and `CT GET/SET LABEL ATTRIBUTES` follow the 4D v11 documentation pages instead (linked in [compatibility.md](compatibility.md)), which added the optional label `frequency`. SDK area events, drawing context and picture APIs audited against the pinned SDK headers. |
| 2 | Minimal plugin external area | Done (macOS; Windows at 100%, 150% and 200%) | `%Chart` area: init (`eAE_InitAdvancedProperties`, which 4D sends for form areas, or `eAE_InitArea`), update, mouse, key, wheel, focus, edit commands, idle redraw. Exercised in a real 4D 21.3 form by `form_test` (see below), and on Windows 11 in 4D 21.2 at 100%, 150% and 200% display scaling (G1). |
| 3 | Chart document model | Done | Native tests `objects_and_scopes`, `groups_and_arrangement`, `area_to_area`. |
| 4 | Core chart layout | Done | All 14 chart types; `layout_every_chart_type`, `render_every_type_to_png`. |
| 5 | Integrate Skia | Done | Universal static link; system-only imports; `export_all_formats`. |
| 6 | Integrate Dear ImGui | Done (macOS; Windows at 100%, 150% and 200%) | Menu bar, chart and object toolbars, tooltips, rendered through Skia with the ImGui 1.92+ texture protocol. Shown in a 4D form by `form_test` on macOS and Windows; hand checks on Windows open (G1). |
| 7 | Native text input adapters | Done; Windows checked by self-test, not yet with a real IME | While a text object is edited, macOS routes keys through an `NSTextInputClient` view (composition inline and underlined, candidate window at the caret); Windows subclasses the focused 4D window for IMM32 `WM_IME_COMPOSITION` (restored when editing ends). The composition never enters the document or undo history (`editor_tests`). |
| 8 | Editing and undo/redo | Done | Snapshot undo/redo in the core; `serialization_roundtrip_and_undo`, tool4d `test_objects`. |
| 9 | Legacy command compatibility | Done | All 115 commands implemented, including live field and expression references (Show Values, 6006) and `CT PRINT MERGE`. Matrix: [compatibility.md](compatibility.md). tool4d tests cover every command family. |
| 10 | Document persistence | Done | Versioned JSON (`com.4d.chart`, version 1); embedded in PNG `tEXt` and SVG `<metadata>` for picture round trips. |
| 11 | Image and document export | Done | PNG, JPEG, PDF, SVG via `CT SAVE DOCUMENT`, `CT Area to picture`, `CT Get chart picture`. |
| 12 | Remaining chart types and 3D | Done | 2.5D projection with rotation/elevation, walls, painter's ordering; 3D column, line, area, surface, triangle, spike. |
| 13 | Compatibility and performance testing | Ongoing | 19 native tests, link-closure check, 6 tool4d suites, compiled preemptive test (4 workers), concurrency test (8 threads), real-form check on macOS. No legacy sample documents were available (DESIGN §11.2). |

## Proof-of-concept gates (DESIGN §14)

| POC | Status |
|---|---|
| 1 SDK external-area lifecycle | Done on macOS (4D 21.3 form) and Windows (4D 21.2 form, 100%, 150% and 200%). |
| 2 Skia rendering inside 4D | Done on macOS: 4D hands the area a flipped CGContext (top-left origin) at the Retina backing scale, for window updates and `FORM SCREENSHOT` alike; `present` reads the context transform and handles either orientation. Windows: the window HDC path draws upright, in place, clipped and sharp at 100%, 150% and 200% (`form_test` screenshots). |
| 3 Dear ImGui integration | Done, one ImGui context per area; shown on macOS and Windows. |
| 4 Native Unicode text input | Done on macOS (`form_test_ime`); Windows IMM32 path passes `form_test_ime` (self-test messages); not yet typed with the Microsoft IME by hand (G3). |
| 5 Thread-safe offscreen rendering | Done: per-area mutex, no global mutable chart state, `concurrent_offscreen_rendering` test. Commands are declared `threadSafe` except record, field, clipboard, file-dialog, printing and callback commands. `test_compiled` (part of `test_all`) compiles the project, so the 4D compiler checks every preemptive method against the manifest's thread-safety flags, then runs `test_preemptive` in a second tool4d opened in compiled mode: 4 preemptive workers create, export and re-import charts concurrently. |
| 6 Export parity | Done: one `Scene` feeds raster and vector backends. |

## Launch materials

[PLAN-LAUNCH.md](PLAN-LAUNCH.md) plans what follows the features: a class-based component layer,
a tutorial project, a migration guide, a manual, a feature site and a brochure. Legacy binary
documents and templates are dropped by decision: [legacy-formats.md](legacy-formats.md).

## Interface parity

[PLAN-UI-PARITY.md](PLAN-UI-PARITY.md) covers dialogs, rulers, alerts, text styles, button mode
and the five interface languages, in phases. Phase 1 (string table, language selection, CJK UI
font, dialog panel framework) is done.

## Templates

File > Save as Template (1006) and the templates it writes, `<area name>_` in the database folder,
are done. Each area on a form loads its template at init (screen and print instances) and updates
its charts made from records. In client/server, area properties 0 (saving) and 1 (loading) default
to the server, as the 2004 reference states, and go through `PA_DocumentExistOnServer`,
`PA_ReceiveDocumentFromServer` and `PA_SendDocumentToServer`. A probe with 4D Server 21.2 and a
remote client showed that these routines still work and keep the file in the server's database
folder. `template_test` checks single-user in real 4D; the server path was checked with 4D Server
21.2 and a remote client on the same Mac. Client-side templates (property 0) use
`Get 4D folder(4D Client database folder)`: on the same machine as the server, 4D points the client
at the server's own folder, so that path still needs a check with a client on another machine.

## Open gates

The automated Windows parts of G1, G3 and G6 pass in real 4D on Windows; what remains there
is hand checks, other display scales and real printers. See
[WINDOWS-HANDOVER.md](WINDOWS-HANDOVER.md) for the steps and what done means.

| Gate | What is needed |
|---|---|
| G1 | macOS (Retina) done by `form_test`: drawing position and orientation, clipping, scale, a posted click selecting the chart, Backspace deleting it, a double-click opening a text object and typed characters (including CJK) inserted, `CT ON EVENT`. Windows 11 (ARM64, x64 4D 21.2 under emulation) at 100%, 150% and 200% display scaling: `form_test` and `form_test_ime` pass and their screenshots are right (area at (20, 30) pt, upright, clipped, sharp). The ImGui chrome is laid out in points at every scale (its style sizes follow the display scale), so the toolbar row fits the 600 pt area at 100% too. Still to check by hand: macOS non-Retina, the Edit menu in a form, drags with a real mouse, and on Windows: real-mouse drags, the toolbar and tooltips, the Edit menu, clipboard to and from other applications, dark mode. |
| G2 | Done: **Build and Test** on PR #1 builds with ClangCL, passes the native tests, the link-closure check, the tool4d suites and Windows staging. |
| G3 | macOS done: `form_test_ime` (with `CT_IME_SELFTEST=1`) sends real key events through the input view, then an input-method composition and commit, in a 4D form. Windows: `form_test_ime` with `CT_IME_SELFTEST=1` passes too (`Helloab日本`): real key messages go through 4D's message loop to the subclassed window, then the IME message sequence (`WM_IME_STARTCOMPOSITION`, `WM_IME_COMPOSITION`, `WM_IME_ENDCOMPOSITION`) with scripted composition strings; the composition shows inline and underlined, and the window procedure is restored when editing ends. Still to check by hand: typing with the Japanese IME on macOS, and on Windows the Microsoft IME (candidate window at the caret, Escape cancelling a composition, closing the form while composing). DESIGN §5.2 names TSF; IMM32 messages are what TSF delivers to windows without their own TSF support. |
| G4 | Done: `test_compiled` (see POC 5), on macOS and Windows CI. |
| G5 | Production signing. macOS needs the `release-signing` environment and Apple secrets. Windows Artifact Signing needs this repository enrolled in the central signing policy. The signed **Build** workflow is dispatched only with explicit authorization. |
| G6 | Done: `CT PRINT`, File > Print, live references and `CT PRINT MERGE` (one page per record). Tested in tool4d through a PDF file destination, which 4D accepts on macOS only. On macOS the print path also uses 4D's current printer (its CUPS queue name mapped to AppKit's display name through Print Core) and 4D's file destination (2), which saves the job as a PDF without a dialog (`test_area`); without Page Setup the paper takes the document's orientation, because PDFKit's auto-rotation placed a landscape page partly off portrait paper. On Windows, `CT PRINT` and `CT PRINT MERGE` print to 4D's current printer (`Get current printer`), and 4D's file destination (2, which 4D accepts on Windows) writes the printer output to that path without a dialog; `test_area` uses Microsoft Print to PDF that way (helpers `pdf_destination_set`, `pdf_wait`, `pdf_destination_restore`) and skips only when that printer is missing. Windows form printing needs 4D's legacy (GDI) printing layer: with the default Direct2D layer 4D 21.2 gives the printed area init and deinit events only, so it is blank; with `SET PRINT OPTION(Legacy printing layer option; 1)` it sends `eAE_GetPrintSize` and `eAE_PrintBand`, and the chart prints at its place at 300 dpi. `print_form_test` and `page_setup_test` (with `CT_PAGESETUP_SELFTEST=1`) pass on Windows; their PDFs were checked outside 4D (A4 landscape `/MediaBox`, image placement and dpi). No physical printer was available: real-printer checks, the print dialog (cancel gives 20), the Page Setup dialog by hand and a machine without printers (59) remain open on Windows. `test_records` runs in a second tool4d with a data file (the runner is dataless). Printing a form that contains the area is done on macOS: 4D gives the printed form a new area instance (`fPrintingMode` set in its init properties), whose document the form method fills, for instance in On Printing Detail; the area answers `eAE_GetPrintSize` with its height and draws the document (no toolbar) at 300 dpi or more on `eAE_PrintBand`. `print_form_test` prints `chart_print` to a PDF file and checks the result (the first, empty attempt had a form without markers, so its detail band was 0 pt tall). On Windows the print DC is mapped from points to the printer's dpi; not yet checked in 4D. Page Setup (File > Page Setup, `CT DO COMMAND` 1008) is done: it shows 4D's own page setup dialog (`PRINT SETTINGS(1)`, started in the document's orientation), then reads the orientation, printable area and printable margins of the 4D process; the document stores the paper and margins and its size becomes the printable area (undoable). Printing then puts each page on that sheet at 100%: the PDF page is the sheet, macOS sets the paper and orientation, Windows passes them to the printer in a `DEVMODE` and offsets by the printer's physical margin (checked with Microsoft Print to PDF, whose margins are 0; not yet with a printer that has margins). AppKit's `NSPageLayout` run directly from a plugin command throws inside 4D (and then crashes it), so the dialog is 4D's. `page_setup_test` checks the path in real 4D (with `CT_PAGESETUP_SELFTEST=1` the dialog is skipped as if confirmed); the dialog itself was checked by hand on macOS. Open: legacy binary document import (needs sample files). |

## Checking the area in a real 4D form

tool4d has no forms, so `form_test` runs in the 4D application. It opens `chart_form`, draws a
chart in the `%Chart` area, takes `FORM SCREENSHOT`s, posts a click that selects the chart, Backspace
that deletes it, a double-click into a text object and typed text, checks each result and the
`CT ON EVENT` callbacks, then writes `form_result.json` and the screenshots
to the 4D Logs folder (in dataless mode, `~/Library/Application Support/4D/Chart/Logs`).

```bash
open -W -n -a "/Applications/4D 21.3 LTS (100719)/4D.app" --args --project "$PWD/Chart/Chart-test/Project/Chart.4DProject" --opening-mode interpreted --dataless --user-param form_test
```

On Windows (results in `%APPDATA%\4D\Chart\Logs`; `-RedirectStandardError` captures the
`CT_TRACE` output; `4D.exe` is in the `4D` folder of the 4D installation):

```powershell
$env:CT_TRACE = '1'  # optional; add $env:CT_IME_SELFTEST or $env:CT_PAGESETUP_SELFTEST as needed
Start-Process -Wait $fourD -ArgumentList '--project', "`"$PWD\Chart\Chart-test\Project\Chart.4DProject`"", '--opening-mode', 'interpreted', '--dataless', '--user-param', 'form_test' -RedirectStandardError trace.txt
```

For form printing, run the same with `--user-param print_form_test` (no posted events, so focus does
not matter): it writes `print_form.pdf` and `print_form_result.json`. The init event's properties
must be read directly: `PA_GetPluginProperties` marks the init event handled, and 4D then sends the
area no mouse events.

For forms outside the main process, run with `--user-param process_form_test`: a form opened in a
new process prints through the system print operation (which the plugin runs on the main thread) and
opens the Options panel (`process_form_result.json`, `process_form.png`). `test_records` checks
`CT PRINT MERGE` in a new process and in a worker.

For Page Setup, run with `--env CT_PAGESETUP_SELFTEST=1 --user-param page_setup_test`: it sets
4D to landscape, runs File > Page Setup without the dialog, and checks the stored page, the new
document size, the printed PDF and undo (`page_setup_result.json`). Without the variable the dialog
opens and the same checks run on what is chosen there.

For the native text input path, run the same with `--env CT_IME_SELFTEST=1` and
`--user-param form_test_ime`: the plugin then posts real key events and makes an input-method
composition (にほん) and commit (日本) once editing starts; the result must read `Helloab日本`.

`open` makes 4D the active application, which `POST CLICK` and `POST KEY` need: keep other windows
from taking the focus while it runs. Set `CT_TRACE=1` in the
environment (`open --env CT_TRACE=1 --stderr <file>`) to log area events and drawing to stderr.
Findings from the first run: form areas are initialized with `eAE_InitAdvancedProperties`, not
`eAE_InitArea`; the context is flipped; 4D may not send `eAE_MouseUp`, so the area ends a press when
the system reports the button released.

## Deliberate deviations

See the Notes column of [compatibility.md](compatibility.md). The main ones: the color longint is
`0x00RRGGBB`; the index palette is the classic Macintosh 256-color palette; pictures are PNG
(not PICT) with the document embedded; text styles apply per text object; areas are never shown as
a button.
