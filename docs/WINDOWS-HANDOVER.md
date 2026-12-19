# Windows handover: testing and closing the Windows gaps

This document is for a Claude Code session (or a person) working on **Windows** with 4D
installed. Everything in the plugin is implemented and tested on macOS. On Windows the plugin
builds, passes the native tests and the tool4d suite in CI, and has been signed once by the
central signing service, but **nothing interactive has ever run in a real 4D on Windows**. Your
job is to run the checks below, fix what fails, and record the results.

> **Status after the first Windows session** (Windows 11 ARM64, x64 4D 21.2 under emulation,
> 200% display scaling, no physical printer): ctest, tool4d `test_all`, `form_test`,
> `form_test_ime` (new Windows `CT_IME_SELFTEST`), `print_form_test` and `page_setup_test`
> (self-test) pass. `CT PRINT` now honours 4D's current printer and file destination (2).
> Windows form printing needs `SET PRINT OPTION(Legacy printing layer option; 1)`. Still open:
> the hand checks in 3.1 and 3.2, 100% and 150% scaling, the Page Setup and print dialogs by
> hand, and real printers. Details are in [PLAN.md](PLAN.md) (G1, G3, G6).

Read first, in this order:

1. [AGENTS.md](../AGENTS.md) and [SKILL.md](../SKILL.md): repository rules (workflow generation,
   release names, what must never be done without authorization).
2. [docs/PLAN.md](PLAN.md): the gates. You are closing the Windows parts of **G1**, **G3** and
   **G6**.
3. [DESIGN.md](../DESIGN.md) only as needed.

## Ground rules

- **Do not** run the **Build** release workflow (`release.yml`), create releases or tags, run
  `scripts/set-release-secrets.sh`, read secret values, or change credentials or the signing
  policy. Signing and publishing need the owner's explicit go-ahead, given separately.
- Workflows are generated from `templates/plugin-pipeline` with
  `scripts/generate_plugin_pipeline.py`. Never edit a generated workflow by hand.
- Work on a branch and open a pull request against `main`; do not push to `main`. The unsigned
  **Build and Test** workflow runs on every PR (macOS and Windows) and must stay green.
- Commit messages end with the attribution line your session is given.
- Keep fixes cross-platform-safe: after a change to shared code (`Chart/src/core`, `ui`,
  `render`, `plugin/Commands.cpp`, `plugin/PluginArea.cpp`), CI's macOS job must still pass. You
  cannot run the macOS 4D form tests; say so in the PR if you touched code they cover.
- The plugin's static imports must stay **system DLLs only** (checked by `link_closure` and by
  Windows staging). If you need a non-system DLL function (for example from `winspool.drv`), load
  it at run time with `LoadLibraryW`/`GetProcAddress`, as `print()` in `Host.cpp` does.

## 1. Set up

Requirements: Visual Studio 2022 with the **C++ Clang tools for Windows** (ClangCL toolset),
CMake 3.21 or later, Git, Python 3.12 or later, PowerShell 7, and **4D 21.3 LTS** (the project's
`compatibilityVersion` is 2100). For tool4d, either use the one inside the 4D installation or
download it as CI does (`.github/actions/tool4d-test/action.yml`).

```powershell
git clone --recurse-submodules https://github.com/miyako/4d-plugin-4D-Chart.git
cd 4d-plugin-4D-Chart
git switch -c windows-checks
```

Build (this is exactly what CI and the signing verifier run):

```powershell
./tools/build-windows.ps1
```

or by hand:

```powershell
cmake -S Chart -B Chart/build -A x64
cmake --build Chart/build --config Release --parallel
```

The build writes the plugin into the test project:
`Chart/Chart-test/Plugins/Chart/Contents/Windows64/Chart.4DX`, with `manifest.json` and
`constants.xlf` in `Chart/Chart-test/Plugins/Chart/Contents/Resources`. Configure downloads the
pinned Skia (skia-pack m144) and checks its SHA-256.

## 2. Automated checks (should already pass)

```powershell
ctest --test-dir Chart/build -C Release --output-on-failure
```

Expect 3 tests: `chart_tests` (20 cases), `editor_tests`, `link_closure`.
Run through ctest. Started directly, `chart_tests` writes its `export-*` sample files into the
current directory, so don't run it from the repository root (or delete those files afterwards).

```powershell
& "<tool4d folder>\tool4d.exe" --dataless --opening-mode interpreted --startup-method=test_all "--project=$PWD\Chart\Chart-test\Project\Chart.4DProject"
```

The last output line must be `PASS`. `test_all` includes `test_compiled`, which compiles the
project (the 4D compiler checks thread safety) and runs `test_preemptive` in a second tool4d in
compiled mode. Pass `--opening-mode interpreted` explicitly: tool4d otherwise opens in compiled
mode when compiled code exists.

## 3. Interactive checks in real 4D

These run in the 4D application (tool4d has no forms). `DatabaseMethods/onStartup.4dm` dispatches
on `--user-param`, runs one test, and quits 4D. Results go to the 4D **Logs** folder of the
dataless project. On macOS that is `~/Library/Application Support/4D/Chart/Logs`; on Windows it
should be under `%APPDATA%\4D\Chart\Logs`. Confirm it: every result file records the folder in its
`out` property.

Start 4D like this (adjust the path to your 4D installation):

```powershell
$fourD = "C:\Program Files\4D\4D v21.3\4D\4D.exe"
$project = "$PWD\Chart\Chart-test\Project\Chart.4DProject"
Start-Process -Wait $fourD -ArgumentList "--project", "`"$project`"", "--opening-mode", "interpreted", "--dataless", "--user-param", "form_test"
```

Notes that cost time on macOS and will likely apply here too:

- `POST CLICK` and `POST KEY` reach the form only when **4D is the foreground application**.
  Don't touch the machine while a form test runs. A failure with `selectedAfter: 0` and empty
  `events` means the clicks never arrived; rerun before debugging.
- A test that hangs is usually waiting on a dialog (a 4D error, a crash report, a print or page
  setup dialog). Look at the screen before killing 4D. Kill only the 4D process you started.
- `CT_TRACE=1` in the environment makes the plugin log area events and drawing to **stderr**
  (`CT event=…`, `CT present …`, `CT printBand …`). 4D is a GUI application on Windows, so stderr
  may go nowhere: try `Start-Process -RedirectStandardError trace.txt`. If nothing arrives, add a
  Windows fallback (for example `OutputDebugStringA`, or a file named by `CT_TRACE_FILE`) and
  keep it behind the same flag.

### 3.1 G1: the area in a form (`form_test`)

`--user-param form_test` opens `chart_form`. That form has a `%Chart` plugin area at
(20, 30), 600 × 420. The test then:

1. draws a chart and takes screenshots;
2. posts a click on the chart, which must select it;
3. posts Backspace, which must delete it;
4. double-clicks into a text object and types `" 世界!"`.

It writes `form_result.json` and the screenshots `form_1_chart.png`, `form_2_selected.png` and
`form_3_text.png`. Pass means `"pass": true`. Look at the screenshots too: the chart must be the
right way up, in the right place, clipped to the area, and sharp.

Run it at **100%** and at **150%** display scaling (Settings > Display > Scale; sign out and back
in if 4D does not pick it up). At 150%, `backingScale()` in `Host.cpp` reads the DC transform
(`LPtoDP`) and falls back to `LOGPIXELSX / 96`; check that the area is not blurry or offset.

Then check by hand, at both scales:

- dragging a chart or a handle with the real mouse (move and resize);
- the area toolbar (ImGui menu bar and tools) and tooltips;
- the 4D **Edit** menu while the area has focus: Undo, Cut, Copy, Paste, Clear and Select All
  reach the area (`eAE_*Command` events);
- Copy, then paste into another application (the plugin writes the `PNG` clipboard format), and
  paste a PNG copied from elsewhere;
- dark mode: `isDarkMode()` reads `AppsUseLightTheme`.

`form_test_hold` keeps the window open for about 30 timer steps so you can look at it.

### 3.2 G3: Japanese input (IMM32)

`form_test_ime` relies on `CT_IME_SELFTEST`, which is implemented **only on macOS**
(`HostMac.mm`). On Windows that test will report `textContent: "Hello"` and fail. Do one of these:

- **By hand (required at least once):** enable the Microsoft Japanese IME, run
  `form_test_hold`, double-click into the text object, type `nihon` and convert it to `日本`.
  While composing, the text must show inline and underlined, with the candidate window at the
  caret. After committing, `日本` must be in the text, and pressing Escape or clicking elsewhere
  must end editing cleanly. Also cancel a composition with Escape: nothing must be inserted, and
  undo must not contain the composition.
- **Automated (preferred, if feasible):** add a Windows `CT_IME_SELFTEST` in `Host.cpp` that
  drives the subclassed window procedure, sending `WM_IME_STARTCOMPOSITION`,
  `WM_IME_COMPOSITION` and `WM_IME_ENDCOMPOSITION`. It needs a source for the composition
  strings, because the code calls `ImmGetCompositionStringW`. The cleanest way is a small
  indirection that the self-test can feed. Make `form_test_ime` expect the same text,
  `Helloab日本`, on both platforms.

The IMM32 code subclasses the focused 4D window with `SetWindowLongPtrW` while a text object is
being edited (`beginTextInput` / `endTextInput`). Check that the subclass is removed when editing
ends and when the form closes: close the form while composing.

### 3.3 G6: printing on Windows

What's implemented:

- `CT PRINT` / `CT PRINT MERGE` / File > Print: `print()` in `Host.cpp`. It rasterizes each page
  at printer resolution and draws it with `StretchDIBits`. With `printDialog` it opens
  `PrintDlgW`; without it, it uses the **system default printer** (found through `winspool.drv`,
  loaded at run time).
- Form printing (`eAE_PrintBand`): `printBand()` in `PluginArea.cpp` and `present()` with
  `DrawTarget::printing` in `Host.cpp`. 4D's print DC is mapped from points to the printer's dpi
  (`MM_ANISOTROPIC`, 72 → `LOGPIXELSX/Y`), following arealist-pro.
- Page Setup (`CT DO COMMAND` 1008): 4D's own dialog (`PRINT SETTINGS(1)`), so it is shared code.
  Afterwards Windows printing passes the paper and orientation in a `DEVMODE` (`paperDevMode()`)
  and draws the whole sheet offset by `PHYSICALOFFSETX/Y`.

**Known gap: printing can't be tested automatically on Windows.** The macOS tests write PDFs
through 4D's PDF destination (`SET PRINT OPTION(Destination option; 3; path)`). 4D supports that
destination on macOS only, so on Windows:

- `test_area` (in `test_all`) skips its print checks;
- `print_form_test` and `page_setup_test` will report `pass: false`, because no PDF is written.

Also, `CT PRINT` on Windows ignores 4D's print settings: it doesn't use 4D's current printer
(`SET CURRENT PRINTER`) or a 4D file destination; it always goes to the system default printer.

Suggested fix, then use it for the tests:

1. In `printAreaImpl` / `printMergeImpl` (Commands.cpp), read 4D's current printer
   (`Get current printer`, command 788, called through `PA_ExecuteCommandByID` like
   `printDestination()` does). Read the destination too: option 9 gives the type and path.
   Pass both to `host::print` through `PrintJob`, for example as `printerName` and `outputPath`.
2. In `Host.cpp`, create the DC for that printer instead of the default one. When there is an
   output path, set `DOCINFOW::lpszOutput` to it.
3. With the **Microsoft Print to PDF** printer and an output path, `CT PRINT` then writes a PDF
   without a dialog. Check which destination value 4D uses for print-to-file on Windows: read it
   back with `GET PRINT OPTION(Destination option; …)` after setting it, the way `test_area`
   checks for 3.
4. Make `print_form_test` and `page_setup_test` choose by platform: on Windows, select Microsoft
   Print to PDF and the file destination. `Print form` uses 4D's own printing, so it should
   already honour these settings. Keep the macOS branch unchanged.
5. Make the pass criteria platform-neutral. `print_form_test` checks the PDF is larger than
   20,000 bytes (an empty page is a few hundred). `page_setup_test` checks the stored page
   (orientation, paper = area + margins) and that a PDF exists. Check the PDF page size outside
   4D, for example by reading `/MediaBox`. Expected on macOS: `[0 0 842 595]` for A4 landscape.

Checks once file output works:

- `print_form_test`: `chart_print` has its `%Chart` area at (20, 30), 600 × 420. The form method
  fills it in **On Printing Detail**, and the test prints landscape. The PDF must show the column
  chart with the full legend ("Printed"), sharp (300 dpi or more), at the right place on the page.
  If it comes out tiny, huge or shifted, the `MM_ANISOTROPIC` mapping in `present()` is the
  suspect: 4D may already hand over a scaled DC.
- `page_setup_test` with `CT_PAGESETUP_SELFTEST=1` (it skips the dialog as if OK was clicked on
  4D's current settings, which the test sets to landscape): the document size becomes the printable
  area, the stored page is landscape, the PDF page is the whole sheet, and undo restores the size.
  Then run it **without** the variable: 4D's Page Setup dialog opens; choose Landscape and click
  OK. Same results.
- On a real printer, by hand: `CT PRINT($area; 1; 1)` with the dialog, `CT PRINT MERGE` (one page
  per record; `test_records` shows how to get a selection into a data file), File > Print and
  File > Page Setup from the area's toolbar menu, and printing after Page Setup. After Page Setup
  the page must print at 100%, with the document at the chosen margins and in the chosen
  orientation (`paperDevMode()` and the `PHYSICALOFFSET` logic).
- Cancel the print dialog: `CT Error` must be 20.
- With no printer installed: 59.

## 4. Where things are

| Area | Files |
| --- | --- |
| Windows host: drawing, printing, clipboard, IME, mouse, dark mode | `Chart/src/plugin/Host.cpp` (macOS twin: `HostMac.mm`; interface: `Host.h`) |
| Area events, form printing, menu commands | `Chart/src/plugin/PluginArea.cpp` |
| Commands, CT PRINT / PRINT MERGE / Page Setup, 4D calls | `Chart/src/plugin/Commands.cpp` |
| Core (document, layout, undo, page setup) | `Chart/src/core` |
| Editor UI (ImGui), text editing, marked text | `Chart/src/ui/Editor.cpp` |
| Native tests | `Chart/tests/core_tests.cpp`, `Chart/tests/editor_tests.cpp` |
| 4D tests | `Chart/Chart-test/Project/Sources/Methods`, forms `chart_form`, `chart_print`, startup dispatch in `DatabaseMethods/onStartup.4dm` |
| Command compatibility table | `docs/compatibility.md`, generated by `python tools/gen_plugin_tables.py` (notes live in that script; run with `--check` in CI) |
| Gates and status | `docs/PLAN.md` |

SDK facts learned on macOS that matter here:

- Form areas are initialized with `eAE_InitAdvancedProperties` (602), not only `eAE_InitArea` (16).
  The form object's area kind is `%Chart`.
- Read the init event's properties **directly from `fMessage`**. `PA_GetPluginProperties` marks
  the init event handled (`fModifiers = 0x600`), and 4D then sends the area no mouse events.
- 4D may not send `eAE_MouseUp`. The area ends a press when `isMouseButtonDown()` reports the
  button released (Windows: `GetAsyncKeyState`).
- Printing a form creates a **separate** area instance with `fPrintingMode != 0`. It receives
  `eAE_GetPrintSize` (answer the height in `fMessage`) and `eAE_PrintBand`, with the DC or
  CGContext in `fMessage`. A printed form needs marker positions, otherwise its detail band is
  0 pt tall and nothing prints.
- `PA_SelectedRecordNumber` is 0-based; `PA_GotoSelectedRecord` is 1-based.
- Opening native modal UI from a plugin command can fail badly inside 4D (AppKit's page layout
  threw and later crashed 4D). Prefer 4D's own dialogs through `PA_ExecuteCommandByID`.

## 5. Done means

- [ ] ctest and tool4d `test_all` pass on Windows (as in CI).
- [ ] `form_test` passes at 100% and 150%, and the screenshots look right.
- [ ] Hand checks in 3.1 done at both scales; problems fixed or listed.
- [ ] Japanese IME checked by hand; the Windows self-test added if feasible.
- [ ] `CT PRINT` honours 4D's current printer and file destination, or the reason it can't is
      written down.
- [ ] `print_form_test` and `page_setup_test` pass on Windows (with Microsoft Print to PDF), and
      on macOS in CI or by the owner.
- [ ] Real-printer checks in 3.3 done.
- [ ] `docs/PLAN.md` updated: the Windows parts of G1, G3 and G6 marked done, or listed as open
      with what was seen. `README.md` / `README.ja.md` status lines updated if the Windows status
      changed.
- [ ] One PR (or a few focused ones) against `main`, green on **Build and Test**. The PR
      description says what was tested by hand, on which Windows version, at which scales and
      with which printer.

Report anything you couldn't do and why. Don't mark a gate done on the strength of a build alone.
