# Plan: user-interface parity and localisation

Scope, as requested: **user-interface dialogs, rulers, alerts, text styles, button mode, and
localisation (English, Japanese, French, German, Spanish)**. Legacy document import is not
included: it needs sample files.

Sources:
- the 4D Chart 2004 Language Reference: the command pages and the "Command Codes" appendix
  (pp. 230–233);
- the current code, as of `main` at `c5fbac4`.

The 4D 2003 User Reference, which describes the original dialogs, isn't available. So the content
of each dialog is derived from the attributes the language can set, and those choices are marked
"from the API" below.

## Findings that shape the plan

- **Menu command codes.** The appendix lists every code. Today these return error 4 or have no
  name:
  - File: Open 1002, Save 1003, Save as 1004, Save as Template 1006, Print Merge 1010,
    Go to Full Window / Return to Form 1012, Import 1013, Export selection as 1014, Export 1015.
  - Edit: Properties 2011, Display menu 4016.
  - Text: the Font, Size, Style, Color and Alignment menus (3001–3005).
  - Chart: New chart 4002, Axis 4003 / 14001–14003, Grid Lines 4004, Titles 4005 / 16001–16003,
    Legends 4007, Values 4009, View 4012, Tips 4017, Options 4010.
  - Object: the menus 5001–5012.
  - Database: 6001–6004.
  - Other Size 8010, Display 17001–17005, Other Width 22006.
  - Align Objects 24006.

  The ImGui menu bar already offers some of these (for example Legend and Values), but not under
  the legacy codes.
- **Button mode.** An area smaller than 300 × 150 is shown as a button titled with the area
  variable's name. Clicking it opens the area in "full-page mode". `CT SET ENTERABLE(area; mode; 1)`
  turns that off in User mode.
- **Alerts.** `changeAlert`: confirm, with Continue or Cancel, when the user changes a chart's
  type. `saveAlert`: when the user closes a document with unsaved changes, offer Save, Don't Save
  or Cancel. A form area saved into a Picture field is saved automatically. `hotlinkType` is
  **obsolete**: nothing to do.
- **Text styles.** `CT SET/GET TEXT ATTRIBUTES` scope -3 means *selected text*. Font, size, style
  and colour can differ within one text object; justification applies to the whole object.
  Today a text object has a single `TextStyle`. The renderer already splits text into font
  fallback runs (`drawTextRuns`, `wrapText`), which is the natural place for styled runs.
- **Rulers.** Display item 9 / menu 17005. Drawn since phase 5 (see Status).
- **Native modal UI is risky inside 4D.** AppKit's page layout panel, run from a plugin command,
  threw and later crashed 4D. Use 4D's own dialogs (`Select document` 905, `ALERT` 41,
  `CONFIRM` 162, `PRINT SETTINGS`) through `PA_ExecuteCommandByID` wherever they fit.
- **Language.** `Get database localization(Current localization)` (command 1009) returns the
  database's language, for example `ja`.
- **Fonts.** The ImGui font is SF or Segoe UI only, with no CJK glyphs. Japanese UI needs a merged
  CJK font: Hiragino Sans on macOS, Yu Gothic UI or Meiryo on Windows. ImGui 1.92's dynamic glyph
  loading avoids prebuilding a large atlas.

## Design decisions (recommended)

1. **Two dialog hosts.**
   - **4D's own dialogs** for files and simple questions: Open, Save as, Save as Template, Import
     and Export use `Select document`; the save alert uses `CONFIRM`, or a three-button ImGui modal
     if Save / Don't Save / Cancel is needed. These are modal, localised by 4D, and safe.
   - **ImGui modal panels drawn inside the area** for chart dialogs: Properties, Options, Axis,
     Titles, Legends, Values, Tips, View, Align, Other Size or Width, Font, Format, and
     Create Merge Selection. They're cross-platform and use the same localisation as the menus.
     They're not modal to 4D: `CT DO COMMAND` opens the panel and returns at once.
     **Deviation:** legacy returned after the dialog closed. Offscreen areas have no UI and still
     return error 4.
2. **Full window = a native window owned by the plugin**: an `NSPanel` on macOS, a popup `HWND`
   on Windows. It hosts a second view of the same document, sharing the area's `api::Area` and
   editor state. Go to Full Window / Return to Form (1012) and button-mode clicks open it. Panels
   too large for a small area also open in it. The window is modeless; closing it returns to the
   form and triggers the save alert where it applies.
3. **Localisation follows 4D**: the language comes from `Get database localization`, falling back
   to English, with an extension area property to override it (documented as non-legacy).
   Strings live in one table per language under `Chart/resources/strings/<lang>.json`, embedded at
   build time, with no files to deploy. `CT MENU STATUS` returns localised names, as the
   localised legacy versions did.
4. **Styled runs in the document model**: a text object becomes content plus a list of runs
   (`start`, `length`, `TextStyle` without justification). The object-level style remains the
   default for unstyled text. The format version goes up, and older documents load unchanged.

## Status

- **Phase 1: done.**
  - A core string table (`Chart/resources/strings/<lang>.json`, embedded by CMake) with
    `i18n::tr`, and the language from 4D or area property 100.
  - Localised menus, tools and `CT MENU STATUS` names, and a CJK font merged into the interface
    font.
  - The in-area panel framework, with Other Size (8010) and Other Width (22006) as its first two
    dialogs.
- **Phase 2, file commands: done.** Open 1002, Save 1003, Save as 1004, Import 1013, Export 1015
  and Export selection as 1014 go through 4D's `Select document` (command 905), from
  `CT DO COMMAND` and the area's File menu. The area keeps the document path for Save; native
  documents use `.4dct`. `CT_SELECTDOC_SELFTEST` answers the dialog for `file_commands_test`
  (tool4d). Still to do in phase 2: New chart 4002, the Display items and the Text and Object
  menu codes. Full window and button mode (phase 6) are also done.
- **Alerts: done.** `changeAlert` and `saveAlert` show the `chart_alert` form of the dialog
  component (its titles come from the plugin's string tables) before a chart type change, and
  before New or Open replaces unsaved changes; Save saves first (Save as without a path). They
  apply to commands the user chooses in the area, not to `CT DO COMMAND`. New now leaves a
  clean document without a path. 4D gives no way to stop a form from closing, so closing a form
  shows no alert. `CT_ALERT_SELFTEST` drives `alert_test` (real 4D) unattended: it opens each
  alert and closes it with a given answer. `alert_click_test` (answers `click`) waits for a
  person instead: verified on macOS with real clicks. The clicked button is read from its
  variable (`chartAlertSave`, `chartAlertDontSave`); `PA_Dial4DGetLastObject` returns nothing here.
- **Rulers: done.** A 16-point band along the top and left of the document when display item 9
  is on, following the scroll, with the selection's extent shaded and the pointer marked. Units
  are inches (eighths) in English and centimetres (halves) in the other languages, instead of
  the points planned below: they read better and match the page setup. Not printed or exported.
  Edit > Display (17001–17005) now toggles the display items from the area.
- **Phase 3, chart and object dialogs: done, except the database ones.** Properties 2011, Options
  4010, Axis 14001–14003, Titles 16001–16003, Legends 4007, Values 4009, Tips 4017, View 4012
  and Align Objects 24006 are modal panels in the area (`Panels.cpp`), from the menus and
  `CT DO COMMAND`. Each edits a copy; OK applies it as one undo step and keeps the panel open
  with the error when a value is out of range. Options shows the type's legacy elements, then
  the extension block that applies (colours, log axis, line shape, markers, trend, donut hole,
  corner radius, leader lines, and the second-axis and as-a-line series). The change alert is
  not involved: chart types still change from the Chart menu. Fixed on the way: Grid Lines 15002
  toggled the series axis of 2D charts in the menu but the values axis in `CT DO COMMAND`; both
  now use the values axis (series for 3D). Tooltips follow the tips status (on request: Ctrl or
  Command held) instead of the contents code.
- **Phase 3, database dialogs: done.** Paste Field 6001 (table and field lists; at the caret, or
  in a new text object), Format 6002 (presets or a format typed in; the label shows it, as
  «[Sales]Amount; $###,##0.00»), Reference 6003 and Unreference 6004 (the value or the label
  becomes text) in a Database menu; New chart 4002 (type, table, category field, and either one
  series per values field or series from a field, as CT Chart selection / CT Chart data, from
  the current selection); Create Merge Selection for Print Merge 1010 and `CT PRINT MERGE`
  table 0. The plugin stores 4D's tables and fields when an area opens; panels that need
  records, printing or reference values hand the work back to it after OK. Not provided: the
  legacy wizard's chart style page (Options does it after creation) and the Query editor button
  of Create Merge Selection.
- **Text styles per character: done.** A text object keeps style runs (font, size, style, colour;
  justification stays the object's), saved in the native format and in undo snapshots. Text
  wraps across runs, each line as tall as its tallest style. In the area, double-click places
  the caret where clicked, a click or drag inside the edited text selects, Shift with the arrow,
  Home and End keys extends, Select All selects all its characters, and the selection is drawn.
  Font, Size (Other Size too), Style and Color items act on the highlighted characters; with no
  highlight, on the selected objects. Typed text takes the style before the caret.
  `CT SET/GET TEXT ATTRIBUTES` scope -3 act on the highlighted characters. Not done: a typing
  style set at an empty caret, copying part of a text with its styles, and Up/Down keys in text.
- **Translations:** all five languages are kept complete as strings are added (a test enforces
  identical keys and placeholders), instead of English first. Phase 7 becomes the native-speaker
  review.
- **The 4D 2003 User Reference is now available locally** (`references/`, not committed). It
  describes about 20 original dialogs, so the panels in phases 2–6 follow its layouts.

## Phases

Each phase ends with native tests, tool4d `test_all` and the real-4D form tests passing, its own
PR, and updates to `docs/compatibility.md` (via `tools/gen_plugin_tables.py`) and `docs/PLAN.md`.

### Phase 1: foundations (localisation and the dialog framework)

- A `ui::Strings` table keyed by stable IDs, with lookup by language and English fallback.
  English is complete first; the other four languages follow in phase 7.
- Every UI string in `Editor.cpp`, `menuStatus` names and alert texts goes through it.
  Number, date and default chart text formats stay as they are.
- Language selection from `Get database localization`, read at plugin init and on area init, plus
  the override property.
- ImGui fonts: merge a CJK font for `ja` (and generally for CJK content in dialogs). Latin
  accented glyphs for fr, de and es are already in SF and Segoe UI; check them.
- A dialog framework in the editor: a modal ImGui panel host (one at a time, Enter/Escape, focus,
  minimum size), driven by the editor's state, so dialogs survive redraws.
- Tests: a string table completeness check in `editor_tests` (every ID in every language,
  placeholders matching); a menu name test for `ja`.

### Phase 2: file and simple commands (4D dialogs)

- Open 1002, Save 1003 (Save as when there's no path), Save as 1004, Save as Template 1006,
  Import 1013 (append), Export 1015 and Export selection as 1014 (PNG / JPEG / PDF / SVG by
  extension or type), all through `Select document`. Keep the area's document path for Save.
- New chart 4002: a chart from the selected data, or the gallery panel from phase 3.
- Display items 17001–17005 and Display menu 4016: toggle the matching `CT SET DISPLAY` items.
- Text menus 3001–3005 / 7001–7999 / 8001–8010 / 9001–9006 / 10001+ / 11001–11003 and Object
  menus 5001–5012, 18001+…22006, 23001–23004, as `CT DO COMMAND` codes with names in
  `CT MENU STATUS`. Most already exist as editor actions; Other Size 8010 and Other Width 22006
  need a small number panel.
- Tests: tool4d tests for every code's availability and name, and for the effect of each
  non-dialog code. Real-4D tests for the dialogs, using a self-test hook like
  `CT_PAGESETUP_SELFTEST` that answers `Select document` with a temporary path.

### Phase 3: chart and object dialogs (ImGui panels)

Panels, with contents from the API:

- **Properties 2011:** print order, change alert, save alert, document size, and the
  enterable / button mode the user may change. From `CT SET PROPERTIES` and `CT SET DOCUMENT SIZE`.
- **Options 4010:** chart type gallery (2D/3D, the 12000/13000 codes) and per-type options. From
  `CT SET CHART OPTIONS` and similar.
- **Axis 14001–14003:** scaling (auto, min, max, step), log scale where supported, label format
  and orientation. From `CT SET CHART AXIS ATTRIBUTES` and `CT SET LABEL ATTRIBUTES`.
- **Grid lines 15001–15003, Titles 16001–16003, Legends 4007, Values 4009, Tips 4017:** the
  matching `CT SET CHART …` attributes.
- **View 4012 (3D):** rotation and elevation.
- **Align Objects 24006:** align left, centre or right, top, middle or bottom; distribute.
- **Database:** Paste Field 6001 (table and field picker from the structure), Format 6002,
  Reference 6003 / Unreference 6004.
- **Create Merge Selection (Print Merge 1010, `CT PRINT MERGE` table 0):** choose a table. The
  current selection is used.

Every panel edits the document through the existing core API, so each change is one undo step.

Tests:
- An `editor_tests` case for each panel: open it, set values through the panel model, apply, and
  check the document and undo. ImGui is driven headlessly, as the editor tests already do.
- Real-4D: open each panel from `CT DO COMMAND`, take a screenshot, and close it.

### Phase 4: alerts

- **changeAlert:** before a chart type change from the UI (menus, gallery), a localised
  Continue / Cancel modal. Not for language commands, as in legacy.
- **saveAlert:** when the user closes a document with unsaved changes: New 1001 or Open 1002
  over a dirty document, and closing the full window (phase 6). A Save / Don't Save / Cancel
  modal. Save uses the document path or Save as. Skipped for an area bound to a Picture field,
  which saves automatically.
- Tests: editor tests for both flows (accept and cancel); real-4D with a self-test answer.

### Phase 5: rulers and text styles

- **Rulers:** top and left rulers in the editor, in points, following scroll and zoom, with
  selection marks. Shown per `CT SET DISPLAY(area; 9; …)` / 17005; hidden in printing and
  export. Editor tests check the hit-test offsets with rulers shown.
- **Text styles:**
  1. The core model: runs with serialization, undo, and run splitting and merging on insert or
     delete.
  2. Layout: wrapping across runs, mixed line heights.
  3. The renderer: per-run font, size, style and colour, merged with the font fallback runs.
  4. The editor: a selection inside the text being edited, and Text menus applying to the
     selection.
  5. The commands: `CT SET/GET TEXT ATTRIBUTES` scope -3 = the selected characters.
     `CT GET TEXT ATTRIBUTES` returns -1 or "mixed" where legacy did; check the page, and use
     the first character's value otherwise.
  6. Copy and paste of styled text inside the plugin.

  Tests: core tests for run editing and serialization; renderer golden images for mixed runs;
  tool4d for scope -3.

### Phase 6: button mode and full window

**Done, with a different host than planned below.** The full window is a 4D dialog, not a native
window: the form `chart_window` of an internal component shipped in the bundle
(`Resources/Internal Components/chart_dialogs.4dbase`, as AreaList Pro does), opened with
`PA_OpenDialog` and run in a `PA_ModalDialog` loop. Its plugin area is a second reference to the
same `api::Area` (`Registry::alias`), so both views edit one document and closing the window drops
only the alias. Button mode opens it on the mouse press (4D does not send a mouse up for a posted
click). Tests: `full_window_test` and `button_mode_test` (real 4D, `CT_FULLWINDOW_SELFTEST=1`), the
native `button_mode_draws_a_titled_button` and `registry_alias_shares_the_area`. Not yet done: the
save alert on closing (phase 4) and panels that don't fit opening in the full window.

**The component ships as a `.4DZ`.** Given a bare project folder, 4D 21 writes a
`Project/DerivedData` cache into it the first time it opens `chart_window`: that broke the
bundle's signature seal, and in a read-only install 4D stopped inside `PA_OpenDialog`. 4D opens a
`.4DZ` read-only, so the bundle now holds only
`Resources/Internal Components/chart_dialogs.4dbase/Contents/chart_dialogs.4DZ`. The archive is
interpreted (sources only): a compiled one also needs `Libraries/lib4d-<arch>` native code (4D
refuses it on Apple Silicon without it), a second binary to sign. 4D treats a `.4DZ` as interpreted
only if it has a `Project/Sources/Methods` folder, so the archive always carries one, empty here:
the form's plugin area has no data source (a dynamic variable), so no declarations are needed,
interpreted or compiled. Sources live in
`Chart/dialogs/chart_dialogs.4dbase`; `tools/build_dialogs.py` packs them reproducibly and
`--check` (Canonical checks) verifies the committed archive. Checked in real 4D 21.3: the full
window and button mode tests pass with the bundle writable and read-only, nothing is written,
and `codesign --verify --strict` still passes afterwards.

