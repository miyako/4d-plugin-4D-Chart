# Migrating from the legacy 4D Chart

![Decorative illustration: a pixelated tile joined by a line to a smooth modern one](images/header.jpg)

This guide is for developers who have 4D Chart code written for the plugin that came with 4D
(4D 2004 to v18) and want to run it with this plugin, a reimplementation of the same `CT`
command language with Skia rendering and Dear ImGui editing. It covers what stays the same,
how to install, every command's status, what was dropped and why, the behaviour you will
notice, and how to move code to the ChartKit classes (`cs.Chart`).

Version: **v0.1.1** ([release](https://github.com/miyako/4d-plugin-4D-Chart/releases/tag/v0.1.1)).
What needs a later version is marked "after v0.1.1". Tested with 4D 21 (21.2 and 21.3 LTS).
For the full reference, see the [user manual](../manual/README.md) and its
[command reference](../manual/reference/README.md). Every "after" sample on this page has been
run: see [How the samples are tested](#how-the-samples-are-tested).

**Contents**

1. [Why migrate](#why-migrate)
2. [What stays the same](#what-stays-the-same)
3. [Installing](#installing)
4. [Command compatibility](#command-compatibility)
5. [Legacy documents and templates](#legacy-documents-and-templates)
6. [Behaviour differences](#behaviour-differences)
7. [Moving to the ChartKit classes](#moving-to-the-chartkit-classes)
8. [New things worth adopting](#new-things-worth-adopting)
9. [Checklist](#checklist)
10. [Troubleshooting and FAQ](#troubleshooting-and-faq)

## Why migrate

- **It runs where 4D runs today.** macOS universal (Apple silicon and Intel) and Windows x64,
  in current 4D versions. The macOS build is Developer ID signed and notarized, the Windows
  build Authenticode signed.
- **Your code keeps working.** All 115 commands of the *4D Chart 2004 Language Reference* are
  there, with their names and parameters.
- **Modern output.** Anti-aliased drawing through Skia, Unicode text with font fallback for CJK
  and emoji, high-resolution displays, light and dark appearance. Export to PNG, JPEG, PDF and
  SVG instead of PICT.
- **Server-side charts.** Most commands are thread-safe: offscreen charts can be built and
  rendered to PNG pictures in preemptive processes.
- **More chart features, no new commands.** Bubble, waterfall and stock charts (after
  v0.1.1 also histogram, box plot and heat map), logarithmic axes, smooth and step lines, trend
  lines, donuts, a second values axis, combination charts, gradients, palettes, and lit, perspective 3D charts that turn all the way round, through code
  values the legacy commands left unused ([chart-extensions.md](../chart-extensions.md)).
- **An object layer if you want it.** The ChartKit component (`cs.Chart`) builds charts from
  collections and ORDA entity selections, with chained calls and collected errors.

## What stays the same

- **Command names and signatures.** Every `CT` command keeps its name, its parameters in the
  same order, and its meaning. Code calling them compiles and runs unchanged; integer
  parameters are now 32-bit and text is Unicode, which only widens what they accept.
- **The area model.** An area is a long integer, either the variable of a plugin area on a
  form or the result of `CT New offscreen area`. Objects in it have IDs; scopes (-1 all, 0
  selected, an object ID, -3 the text being edited) and the error sentinel -32000 in output
  parameters work as before. `CT Error`, `CT ON ERROR`, `CT ON EVENT` and `CT ON MENU` too.
- **Charts.** The same 14 chart types (area, column, picture, line, scatter, pie, polar, XY and
  3D column, line, area, surface, triangle, spike) with the same type codes 1-8 and 100-105,
  parts, part specifics and option elements 1 to 8. New types take new codes (9-14), so
  nothing you use changes meaning.
- **The editor.** An area on a form has the File, Edit, Chart, Object, Database and Arrange
  menus, the chart and object tools, and the dialogs, reached through the same command codes
  of `CT DO COMMAND` and `CT MENU STATUS`. The manual's [editor chapter](../manual/03-editor.md)
  describes each menu and panel.

![The interactive area: menus, tools, rulers and a selected chart](images/editor.png)

*An area on a form, in English, with rulers shown. The chart was built with ChartKit.*

The migration paths at a glance:

| What you have | Path |
|---|---|
| Code that calls `CT` commands | Runs unchanged with this plugin. |
| That code, method by method, when you rewrite it | Optional: the ChartKit classes (`cs.Chart`). |
| Legacy documents, templates and chart fields | Not readable: rebuild by code, store in the new format. |

## Installing

The [v0.1.1 release](https://github.com/miyako/4d-plugin-4D-Chart/releases/tag/v0.1.1) has
`Chart-0.1.1.zip` and `Chart-0.1.1.dmg` (the same content), with `SHA256SUMS` to check them.
Each holds the plugin, `Chart.bundle`, and the ChartKit component, `ChartKit.4dbase`. The
first release, [v0.1.0](https://github.com/miyako/4d-plugin-4D-Chart/releases/tag/v0.1.0), installs the same way, but its
ChartKit draws `"#RRGGBB"` colours in black ([details](#2-legend-title-scale-colour-and-value-labels))
and it lacks chart types 9-11 and the 3D options.

1. Check the download against `SHA256SUMS`:

   ```bash
   shasum -a 256 -c SHA256SUMS --ignore-missing
   ```

2. Copy `Chart.bundle` into the `Plugins` folder of your project (next to the `Project`
   folder), or of the 4D application to make it available to every project.
3. To use the classes, copy `ChartKit.4dbase` into the project's `Components` folder. It is
   compiled, so it loads in interpreted and compiled projects.
4. Restart 4D. The commands appear in the *4D Chart* themes of the Explorer, and the chart
   types as the *4D Chart Types* constants (`CT Column chart` and so on).

**In place of the legacy plugin.** Remove the legacy 4D Chart plugin from the project and
from the 4D application folder before adding this one. Both declare the same command names,
so keep exactly one of them where a project can load it.

**Alongside the legacy plugin.** Keep them apart: the legacy plugin in the old 4D version
that runs your current application, this plugin in the new version. That is the setup for
the document rebuild described in [Legacy documents and templates](#legacy-documents-and-templates):
you open each chart in the old version for reference and rebuild it in the new one.

**Forms.** A chart on a form is a plugin area whose type is the plugin's area, `%Chart` (in a
`.4DForm` file: `"type": "plugin"` with `"pluginAreaKind": "%Chart"`). If a converted form's
plugin area shows nothing, open it in the Form editor and choose the 4D Chart area again. The
area variable is the area reference, as before.

**Windows printing.** To print a form that contains a chart area on Windows, turn on 4D's
GDI printing layer first: `SET PRINT OPTION(Legacy printing layer option; 1)`. With the
default Direct2D layer the area prints blank.

## Command compatibility

**115 commands: 66 the same, 49 changed, none unsupported.** The full table, one row per
command with what changed, what to do, whether it can run preemptively and the ChartKit
equivalent, is in [commands.md](commands.md). It is generated from `Chart/commands.json` and
the notes behind the [compatibility matrix](../compatibility.md), so it follows the code.

Most "changed" commands are changed only by additions legacy code never uses (new chart
types, an axis 3, more option elements, more patterns, wider 3D rotation, an area property). The ones that can affect existing code:

| Command | What changed | What to do |
|---|---|---|
| `CT OPEN DOCUMENT` | Reads the new JSON format, or a PNG or SVG made by the plugin; a legacy binary document gives error 17. | Rebuild those charts ([below](#legacy-documents-and-templates)). |
| `CT FIELD TO AREA` | Reads a Picture field. A picture made by the plugin comes back as a chart; any other picture, a legacy one included, replaces the area's objects as a plain picture. | Rebuild those charts and store them again. |
| `CT SAVE DOCUMENT` | Writes JSON (`.4dct`) for type `""` or `"4DCT"`; `"PNG"`, `"JPEG"`, `"PDF"`, `"SVG"` export. | Replace PICT exports with one of these types. |
| `CT Area to picture`, `CT Get chart picture`, `CT Clipboard to picture` | Return PNG, not PICT. | Nothing, unless code inspects the picture's format. |
| `CT AREA TO FIELD` | Writes a Picture field (error 54 for another field type): a PNG with the document embedded. | Nothing for Picture fields; old field contents can't be read back as charts. |
| `CT DO COMMAND` | Dialog codes open a panel inside the area and **return while it is open**; error 4 for an offscreen area. | Don't read a dialog's result on the next line; read it later, for example when the user validates the form. |
| `CT RGB to color`, `CT COLOR TO RGB` | The colour value is `0x00RRGGBB`; components stay 16-bit (0-65535) and are reduced to 8 bits. | Build colours with the command, never by hand from the old layout. |
| `CT Font number`, `CT Font name` | Numbers come from the plugin's own table, not from the system's font IDs. | Replace stored font numbers with `CT Font number("name")`. |
| `CT GET CHART OPTIONS` | Can return 40 elements when extension options are set. | Size arrays from the result. |
| `CT Get chart type` | Can return 9-14 for the new chart types; after v0.1.1 users can also pick them in Chart > 2D. | If code branches on the type, handle them or treat them as "other". |
| `CT SET REFNUM` | An unknown object ID gives error 12 instead of doing nothing silently. | Check `CT Error` if you rely on it. |
| `CT MENU STATUS` | Names are in the area's interface language. | Set the language (area property 100) before comparing names. |
| `CT PRINT`, `CT PRINT MERGE` | Print to 4D's current printer and honour 4D's print destination options. | Use `SET CURRENT PRINTER` and `SET PRINT OPTION`. |
| `CT SET PROPERTIES` | The change and save alerts work in an area on a form; closing a form shows no save alert; `hotlinkType` is stored only. | Save documents in code before a form closes. |

Two compiler details also apply to every command: a trailing parameter can't be declared
optional in a plugin manifest, so omitting one (for example `CT Error` without its message)
compiles with the warning "Missing parameter in the plug-in procedure call" and passes 0 or
an empty string; and a bare `CT Error` must be assigned to a variable, not directly to an
object property, which the compiler rejects.

## Legacy documents and templates

**Dropped on purpose:** the plugin does not read or write the binary document and template
formats of the legacy plugin. The decision and its reasons are in
[legacy-formats.md](../legacy-formats.md):

- the format was never published;
- no legacy documents or templates were available to test an importer against, and an importer
  written blind could misread files without saying so;
- some legacy drawing details (QuickDraw patterns, bitmap fonts, PICT pictures) have no exact
  equivalent, so even a working import would need every chart checked by a person.

What happens instead:

| Situation | Result |
|---|---|
| `CT OPEN DOCUMENT` on a legacy file | Error 17 (wrong file type); the area is unchanged. |
| `CT FIELD TO AREA` on a Picture field written by the legacy plugin | Not a chart: if 4D can convert the picture, it replaces the area's objects as a plain picture. |
| A legacy template `<area name>_` in the database folder | Not loaded; the area starts empty. |
| `CT SAVE DOCUMENT` with type `""` or `"4DCT"` | Writes the new JSON format. |

Pictures are converted to PNG when 4D can convert them. `CT Place picture` adds one as a
picture object; `CT PICTURE TO AREA` and `CT FIELD TO AREA` replace the area's objects with it.
Only pictures made by this plugin (PNG or SVG with the document embedded) come back as editable
charts.

### The alternative: charts as code, documents in the new format

Charts built by code need nothing: the same methods build the same charts. For charts that
exist only as legacy documents, templates or field contents:

1. **In the old 4D version**, export each chart as a picture for reference (for example with
   `CT Area to picture`, or a screenshot of the area).
2. **In the new version**, write the code that builds the chart, or rebuild it by hand in the
   area. Compare with the reference.
3. **Store it in the new format**, the way the old one was stored:
   - a document: `CT SAVE DOCUMENT(area; path; ""; -1)` (or `$area.save(File(...))`);
   - a field: `CT AREA TO FIELD`, or a Picture attribute set from `$area.picture()`;
   - a template: open the area on its form and choose File > Save as Template, or run
     `CT DO COMMAND(area; 1006)` there. It writes `<area name>_` in the database folder (on the
     server in client/server, by default), and every area of that name starts with it.

If you have many charts of the same shape, write one method per shape that takes the data,
and keep the method rather than the document: it is easier to review than a binary file and
works in any later version. The samples in [Moving to the ChartKit classes](#moving-to-the-chartkit-classes)
show such methods.

If legacy sample files and a description of the format become available, an import tool
outside the plugin remains possible; none exists today.

### Other things not provided

From the [UI parity plan](../PLAN-UI-PARITY.md):

- **Hot links.** `hotlinkType` (`CT SET PROPERTIES`) is stored and returned, nothing more.
- **New chart wizard.** The chart style page is not provided: set options after creation
  (Chart > Options). Create Merge Selection has no Query editor button: query before printing.
- **Text editing.** Not done: a typing style set at an empty caret, copying part of a text with
  its styles, and the Up and Down keys inside text.
- **Save alert on closing.** 4D gives a plugin no way to stop a form from closing, so closing a
  form shows no alert. Save in the form's code before it closes, for example in the button that calls `ACCEPT`.

## Behaviour differences

Everything here is documented in the [compatibility matrix](../compatibility.md) and the
plans; this section gathers what you will notice.

### Rendering

Drawing goes through [Skia](https://skia.org): anti-aliased shapes and text, sharp on
high-resolution displays, the same drawing path for the screen and every export format, so a
PNG, a PDF and the screen agree. Expect charts to look smoother and slightly different from the
legacy QuickDraw output: compare them with a reference picture, not pixel by pixel.

- **Patterns.** Fill patterns 4-36 are drawn as 8 × 8 bitmap patterns tinted with the
  colour. Line patterns become dashes, which survive vector export. Pattern 1 is none, 2 the
  background (white), 3 solid.
- **Text styles.** Bold and italic select the font's faces; underline is drawn; outline draws
  the glyphs as strokes; shadow adds an offset grey copy.
- **Appearance.** The menus, tools and panels of an area on a form follow light or dark
  appearance. The document itself (charts and drawn objects) keeps its own colours.

### Fonts

- Font numbers come from the plugin's own table, the same on every platform and in every
  session for the common faces: 0 is the default face (Helvetica Neue on macOS, Segoe UI on
  Windows), then Helvetica, Arial, Times New Roman, Courier New, Verdana, Georgia, Menlo,
  Segoe UI, Hiragino Sans, Yu Gothic UI and Meiryo. Other names get the next free number when
  first used, which can differ between sessions. They are **not** the legacy Mac or Windows
  font IDs: code that stored numbers needs `CT Font number("name")` instead.
- A font that isn't installed draws in the default face. Characters the font lacks (Japanese,
  emoji) are drawn with a fallback font.

### Colours

- The colour value is `0x00RRGGBB`. `CT RGB to color` and `CT COLOR TO RGB` still use 16-bit
  components (0-65535); `CT RGB to color(65535; 0; 0)` is red.
- `CT Index to color` uses the classic Macintosh 256-colour palette (1 white, 256 black);
  `CT Color to index` returns the nearest index.
- Default series colours come from a palette you can change (option element 32): the plugin's
  default, the classic 16 colours, colour-blind safe, greys or pastel. Colours you set by code
  stay when the palette changes.

### Pictures, documents and the clipboard

- Pictures from the plugin are PNG with the chart document embedded in a text chunk; SVG
  exports carry it in their metadata. Both open as editable charts again.
- `CT Clipboard to picture` reads PNG, TIFF or PDF and returns PNG; `CT PICTURE TO CLIPBOARD`
  writes PNG.
- A document is at most 3500 × 3500 points.

### Printing

- `CT PRINT` prints the document page as vector PDF through the system on macOS, at printer
  resolution on Windows, to 4D's current printer (`SET CURRENT PRINTER`), with the print
  dialog when asked. Error 20 when the user cancels, 59 when there is no printer.
- 4D's print destination is honoured: `SET PRINT OPTION(Destination option; 2; path)` writes the
  output to a file without a dialog (a PDF on macOS; on Windows the printer's output, a PDF with
  Microsoft Print to PDF), and destination 3 (macOS) writes the PDF directly.
- File > Page Setup (1008) shows 4D's page setup dialog and stores the paper and margins in the
  document; without it, the paper takes the document's orientation.
- `CT PRINT MERGE` prints one page per record of the current selection, keeps the current
  record, and with table 0 opens Create Merge Selection in an area on a form.
- Windows form printing needs the legacy (GDI) printing layer, as above.

### Dialogs, alerts and the full window

- **Dialogs are panels drawn inside the area** (Options, Axis, Titles, Legends, Values, Tips,
  View, Properties, Align Objects, Other Size and Width, and the Database dialogs). OK applies
  the changes as one undo step. `CT DO COMMAND` opens a panel and returns at once; the legacy
  command waited for the dialog to close. An offscreen area has no panels (error 4).
- **File dialogs** (Open, Save as, Import, Export) are 4D's own `Select document`; Page Setup is
  4D's page setup dialog.
- **Alerts.** With `CT SET PROPERTIES`, changeAlert asks Continue or Cancel before the user
  changes a chart's type in the area, and saveAlert asks Save, Don't Save or Cancel before New or
  Open replaces unsaved changes. Commands run by `CT DO COMMAND` show no alert.
- **Button mode.** An area on a form narrower than 300 or shorter than 150 points shows a button titled with its
  variable name; clicking it opens the document in a full window. `CT SET ENTERABLE(area; mode; 1)`
  shows the document at any size instead.
- **Full window.** Go to Full Window (1012) opens the area's document in a resizable modal
  window; Return to Form closes it.

![The Options dialog, drawn inside the area](images/panel-options.png)

*Chart > Options (`CT DO COMMAND(area; 4010)`) with the legacy options and the extension block.*

### Rulers, display and language

- Rulers (`CT SET DISPLAY` item 9, Edit > Display) are drawn along the top and left of the
  document, in inches in English and centimetres in the other languages. They are not printed or
  exported.
- The menu bar, chart tools and object tools items of `CT SET DISPLAY` map to the area's
  toolbar.
- The interface (menus, tools, panels, `CT MENU STATUS` names) is in English, Japanese,
  French, German or Spanish. It follows 4D's language; area property 100 chooses one:
  `CT SET AREA PROPERTY(area; 100; 2)` for Japanese, area -1 for every area created afterwards.
  The non-English texts are drafts awaiting native-speaker review.

### Text

- Text is Unicode throughout, including input methods for Japanese and other languages.
- Font, size, style and colour can change inside one text object. `CT SET TEXT ATTRIBUTES` and
  `CT GET TEXT ATTRIBUTES` with scope -3 act on the highlighted characters of the text being
  edited (error 46 when no text is edited); justification belongs to the whole object.
- Field and expression references (`CT INSERT FIELD`, `CT INSERT EXPRESSION`) are live:
  `CT DO COMMAND(area; 6006)` switches between their labels («[Table]Field») and their values,
  which are refreshed when the mode changes, when a form loads a record and per record in
  `CT PRINT MERGE`.

### Area properties and client/server

- Area properties 0 and 1 (where a remote client saves and loads templates) default to 1, the
  server. Templates on the server stay in its database folder.
- Tips (`CT SET TIPS ATTRIBUTES`) appear as a hover label in an area on a form.

### Processes

Commands that touch records, fields, printing, the clipboard, dialogs or event callbacks are
not thread-safe; the rest are, and can run in preemptive processes. The *Preemptive* column of
[commands.md](commands.md) lists them. The compiler checks this for you when a method is set to
run preemptively.

## Moving to the ChartKit classes

You don't have to: the commands are the stable base and stay. ChartKit (`cs.Chart`) is a
layer on top for new code, or for methods you are rewriting anyway.

| Instead of | ChartKit |
|---|---|
| a long integer area | `cs.Chart.Area`: `.new()` offscreen, `.new(areaVariable)` for a form area; `.ref` is the long integer |
| an object ID for a chart | `cs.Chart.Chart`, from `Area.chart()` or `Area.chartFromEntities()` |
| an object ID for a drawn object | `cs.Chart.Shape`, from `Area.text()`, `.rectangle()`, `.oval()`, `.line()` |
| parallel arrays | collections: `{categories: [...]; series: [{name; values: [...]}]}` |
| `CT Chart selection`, `CT Chart data` on records | `Area.chartFromEntities()` on an ORDA entity selection |
| numeric codes | names: `"column"`, `"bottom"`, `"insideTop"`, `"colorblind"` ... |
| `CT RGB to color`, `CT Font number` | `"#RRGGBB"`, font names |
| `CT Error` after each call | `.errors` (a collection of `{code; message; command}`) and `.ok` |

Every class keeps `.ref` (and `.id` for charts and shapes), so you can mix both styles: call
any `CT` command on `$area.ref` where ChartKit has no member. The classes are documented in
the manual's [ChartKit chapter](../manual/07-chartkit.md) and in
[Component/ChartKit/Documentation](../../Component/ChartKit/Documentation/Classes/Area.md).

In each pair below, the "before" is legacy code, unchanged (hexadecimal literals such as
`0x1B1B` are only there for readability), and the "after" builds the same chart. The tests
check that both give the same chart data, and for samples 1 and 2 the same PNG, byte for byte.

### 1. A chart from arrays

Before:

```4d
var $area; $chart : Integer
ARRAY TEXT($categories; 3)
ARRAY TEXT($series; 2)
ARRAY REAL($values; 6)  // series-major: all categories of series 1, then of series 2
$categories{1}:="Q1"
$categories{2}:="Q2"
$categories{3}:="Q3"
$series{1}:="North"
$series{2}:="South"
$values{1}:=120
$values{2}:=135
$values{3}:=150
$values{4}:=90
$values{5}:=110
$values{6}:=95
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
```

After:

```4d
var $kit : cs.Chart.Area
var $kitChart : cs.Chart.Chart
$kit:=cs.Chart.Area.new()
$kitChart:=$kit.chart("column"; {categories: ["Q1"; "Q2"; "Q3"]; \
series: [{name: "North"; values: [120; 135; 150]}; {name: "South"; values: [90; 110; 95]}]})
```

`chart()` takes the type as a code or a name (`cs.Chart.Type.me.column` is 2), and an
optional size as `CT Chart arrays`: 1 (the default) or 2 the default frame, 3 the document. A
`Null` or missing value is drawn as 0, since the plugin's arrays have no missing value.

![Sample 1](images/01-arrays.png)

### 2. Legend, title, scale, colour and value labels

Before:

```4d
CT SET LEGEND ATTRIBUTES($area; $chart; 1; 1; -1; -1; 8; 0; 0)  // shown, at the bottom
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Sales")  // values axis, left, rotated
CT SET REAL SCALE($area; $chart; 0; 0; 0; 1; 0; 300; 50; 0)  // 0 to 300, a step of 50
$color:=CT RGB to color(0x1B1B; 0x4F4F; 0x7272)
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 100; 3; $color)  // series 1 (part 8, specifics 100)
CT SET CHART LINE ATTRIBUTES($area; $chart; 8; 100; 3; $color; -1)
CT SET VALUE ATTRIBUTES($area; $chart; 3; 1; -1; "###,##0")  // inside, at the top
```

After:

```4d
$kitChart.legend(True; "bottom").title("values"; "Sales").scale(0; 300; 50) \
.color(1; "#1B4F72").values("insideTop"; "###,##0")
```

`.color()` sets both the fill and the line of a series. `scale()` takes `Null` for an
automatic minimum, maximum or step.

![Sample 2](images/02-styled.png)

> **ChartKit v0.1.0:** colours given as `"#RRGGBB"` or `{red; green; blue}` come out black,
> because that version passes 8-bit components to `CT RGB to color`, which expects 16-bit
> ones. Fixed in v0.1.1. With v0.1.0, pass a colour value instead:
> `.color(1; CT RGB to color(0x1B1B; 0x4F4F; 0x7272))`, or `.fill(0x00EEF4FB)` for a shape.

### 3. Chart options and the extension block

Before: read the options, change an element, write them back. The second part uses the
extension block, new in this plugin.

```4d
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)
$options{2}:=1  // column: stacked
CT SET CHART OPTIONS($area; $chart; $options)
// New in this plugin (elements 21-40): the colour-blind safe palette, rounded columns
ARRAY INTEGER($options; 32)
$options{28}:=6
$options{32}:=2
CT SET CHART OPTIONS($area; $chart; $options)
```

After:

```4d
$kitChart.options({stacking: "stacked"; cornerRadius: 6; palette: "colorblind"})
```

`options()` reads the current options first and changes only the names you give, so it never
resets other elements to 0. Names: `horizontal`, `stacking`, `overlap`, `gap`, `points`,
`startAngle`, and for every type `palette`, `logarithmic`, `lineShape`, `markers`, `trend`,
`averagePeriod`, `donutHole`, `cornerRadius`, `leaderLines`, `secondAxis`, `asLines`; any
element by number as `{element21: 1}`. The series colour set in sample 2 stays: a palette
changes only the colours still at the previous palette's values.

![Sample 3](images/03-options.png)

### 4. Drawn objects

Before:

```4d
var $box; $label : Integer
$box:=CT Draw rectangle($area; 300; 10; 420; 50; 6)
CT SET FILL ATTRIBUTES($area; $box; 3; CT RGB to color(0xEEEE; 0xF4F4; 0xFBFB))
CT SET LINE ATTRIBUTES($area; $box; 3; CT RGB to color(0x1F1F; 0x6F6F; 0xB4B4); 1)
$label:=CT Draw text($area; 310; 20; 410; 40; "Total: 700")
CT SET TEXT ATTRIBUTES($area; $label; CT Font number("Helvetica"); 12; 1; -1; 1)
```

After:

```4d
$kit.rectangle(300; 10; 420; 50; 6).fill("#EEF4FB").line("#1F6FB4"; 1)
$kit.text("Total: 700"; 310; 20; 410; 40).font("Helvetica"; 12; ["bold"]; Null; "center")
```

`font()` takes `Null`, 0 or `""` for "leave as it is", where the command takes -1. `fill()` and
`line()` default to the solid pattern.

### 5. Errors

Before: `CT Error` after the calls that matter.

```4d
var $error : Integer
var $message : Text
$chart:=CT Chart arrays($area; 0; 1; $categories; $series; $values)  // 0 is not a chart type
$error:=CT Error($message)  // 31, invalid chart type
```

After: each failed call adds `{code; message; command}` to `.errors` and carries on, so a
sequence is checked once.

```4d
$kit.chart(0; {categories: ["Q1"]; series: [{name: "North"; values: [1]}]})
If (Not($kit.ok))
	// $kit.errors[0]: {code: 31; message: "Invalid chart type."; command: "CT Chart arrays"}
	$kit.errors.clear()
End if
```

`CT ON ERROR` still works with ChartKit, since the classes call the same commands.

### 6. Documents, export and pictures

Before:

```4d
var $picture : Picture
CT SAVE DOCUMENT($area; Temporary folder+"migration.4dct"; ""; -1)  // the native document
CT SAVE DOCUMENT($area; Temporary folder+"migration.pdf"; "PDF"; -1)
$picture:=CT Area to picture($area; -1)  // PNG, the document embedded
CT DELETE OFFSCREEN AREA($area)
```

After: the format comes from the file's extension, or from a second parameter.

```4d
var $file : 4D.File
var $blob : 4D.Blob
var $copy : cs.Chart.Area
$file:=Folder(Temporary folder; fk platform path).file("migration-kit.4dct")
$kit.save($file)
$kit.save(Folder(Temporary folder; fk platform path).file("migration-kit.pdf"))
$kit.save(Folder(Temporary folder; fk platform path).file("migration-kit.svg"))
$picture:=$kit.picture()
$blob:=$kit.toBlob("PDF")  // PNG (default), JPEG, PDF, SVG or 4DCT

// Open it again, in a new area
$copy:=cs.Chart.Area.new()
$copy.open($file)

// Any command still works on .ref: a picture back into an area
$copy.clear()
CT PICTURE TO AREA($copy.ref; $picture)

$copy.close()
$kit.close()
```

To store a chart in a record, assign `$kit.picture()` to a Picture attribute and save the
entity; `CT PICTURE TO AREA` (or `CT FIELD TO AREA` for a field) brings it back as an
editable chart.

### 7. Charts from records

Before: `CT Chart selection` and `CT Chart data` read the current selection of a table.

```4d
ALL RECORDS([Sales])
ORDER BY([Sales]; [Sales]ID; >)
ARRAY LONGINT($fields; 1)
$fields{1}:=Field(->[Sales]amount)
// One category per region (grouped), one series per values field
$chart:=CT Chart selection($area; 2; 1; 1; Table(->[Sales]); Field(->[Sales]region); $fields)
// One category per ID, one series per region
$chart:=CT Chart data($area; 4; 1; 1; 1; Table(->[Sales]); Field(->[Sales]ID); Field(->[Sales]region); Field(->[Sales]amount))
```

After: `chartFromEntities()` takes an ORDA entity selection and attribute names. Values of
the same category are summed, as the grouped commands do.

```4d
$kitChart:=$kit.chartFromEntities("column"; ds.Sales.all().orderBy("ID"); "region"; "amount")
$kitChart:=$kit.chartFromEntities("line"; ds.Sales.all().orderBy("ID"); "ID"; "amount"; "region")
```

The values attribute can be a collection of names, one series each. One difference: a chart
from `CT Chart selection` or `CT Chart data` remembers its table and fields, so
`CT UPDATE CHART` (or `Chart.update()`) rebuilds it from a new selection; a chart from
`chartFromEntities()` holds plain data. To refresh it, build it again from the new entity
selection.

### On a form

Pass the plugin area's variable to the constructor; the area belongs to the form, so don't
call `close()`.

```4d
var $kit : cs.Chart.Area
$kit:=cs.Chart.Area.new(chartArea)  // chartArea: the form's plugin area variable
$kit.language("en")
$kit.chart("column"; $data).frame(40; 30; 560; 330).legend(True; "bottom")
$kit.display("rulers"; True)
```

This is the code that drew the editor screenshot above (`migration_shots` in the test project,
run in 4D, since tool4d has no forms).

## New things worth adopting

All through the existing commands ([chart-extensions.md](../chart-extensions.md); the manual's
[Charts chapter](../manual/04-chart-types.md) shows each type), and as named options in ChartKit:

- **New chart types:** bubble (9), waterfall (10) and stock (11), and after v0.1.1 histogram
  (12), box plot (13) and heat map (14). They read the same category × series × values data
  through a convention (error 29 or 30 when the data doesn't fit). With ChartKit v0.1.1 use the
  codes (`$area.chart(10; $data)`); later versions also take names (`"waterfall"`).
- **3D:** rotation from 0 to 360 degrees (`CT SET 3D VIEW`, or Option/Alt-drag in the area), and
  options 33-39: lighting, perspective, cylinder, cone and pyramid columns, coloured and smoothed
  surfaces with contours, floor shadows. ChartKit names them `lighting`, `perspective`, `shape`,
  `surfaceColors`, `smoothing`, `contours`, `floorMap`, `colorScale` and `shadow`.
- **Chart options 21-32:** logarithmic axes, smooth or step lines, point markers, trend lines
  (linear or moving average), donut holes, rounded columns, pie leader lines, a second values
  axis, series drawn as lines over columns, and default colour palettes.
- **Axis 3**, the second values axis, in the axis, label, title and grid line commands.
- **Gradient fills:** patterns 100-103 in the chart fill commands.
- **Export** to PNG, JPEG, PDF and SVG, from `CT SAVE DOCUMENT` or ChartKit's `save()` and
  `toBlob()`.
- **Preemptive rendering:** offscreen areas in preemptive processes, for dashboards and
  servers. Get the image with `CT Area to picture`: `CT SAVE DOCUMENT` is not thread-safe
  ([example](../manual/06-export-printing.md#charts-in-preemptive-processes)).
- **Interface language:** area property 100.

```4d
var $data : Object
$data:={categories: ["Jan"; "Feb"; "Mar"; "Apr"; "May"; "Jun"]; \
series: [{name: "North"; values: [12; 15; 14; 19; 23; 22]}; {name: "South"; values: [9; 11; 16; 14; 17; 21]}]}
$kit:=cs.Chart.Area.new()
$kit.size(560; 320)
$kit.chart("line"; $data; 3).options({lineShape: "smooth"; markers: "circle"; trend: "linear"; palette: "colorblind"}) \
.legend(True; "bottom").title("values"; "Orders")
```

![Smooth lines, markers and linear trend lines](images/04-extensions-line.png)

```4d
$kit.clear()
$kit.chart("pie"; {categories: ["North"; "East"; "South"; "West"]; series: [{name: "2026"; values: [40; 25; 20; 15]}]}; 3) \
.options({donutHole: 50; palette: "pastel"}).legend(True; "right")
```

![A donut chart with the pastel palette](images/05-extensions-donut.png)

```4d
$kit.clear()
$kit.chart("column"; $data; 3).options({asLines: [2]; cornerRadius: 4; palette: "colorblind"}).legend(True; "bottom")
```

![A combination chart: series 2 drawn as a line over rounded columns](images/06-extensions-combination.png)

```4d
$kit.clear()
$kit.chart(10; {categories: ["Opening"; "Sales"; "Returns"; "Costs"; "Grants"]; \
series: [{name: "Cash"; values: [120; 90; -25; -60; 30]}]}; 3) \
.options({element2: 0}).legend(False).title("values"; "Cash")
```

![A waterfall chart](images/07-extensions-waterfall.png)

By default a waterfall also has a total bar (`element2: 1`) and a legend. In v0.1.1 their labels
(Total, Increase, Decrease), and a stock chart's Up and Down, are in 4D's own language: area
property 100 doesn't change them.

## Checklist

1. **Inventory.** Search the project for `CT ` calls, plugin areas on forms, and where charts
   are stored: documents on disk, templates (`<area name>_` files in the database folder),
   Picture or BLOB fields.
2. **Reference pictures.** In the old 4D version, export a picture of each chart that exists
   only as a document, template or field content.
3. **Install** `Chart.bundle` (and `ChartKit.4dbase` if wanted) in the new version; remove the
   legacy plugin there.
4. **Compile.** Fix any "Missing parameter" warnings you care about, and assignments of a bare
   `CT Error` to object properties.
5. **Fonts.** Replace hard-coded font numbers with `CT Font number("name")`.
6. **Colours.** Check code that builds colour values by hand; use `CT RGB to color` with 16-bit
   components, or `0x00RRGGBB`.
7. **Pictures.** Replace PICT handling with PNG; replace PICT exports with `CT SAVE DOCUMENT`
   types `"PNG"`, `"JPEG"`, `"PDF"` or `"SVG"`.
8. **Dialogs.** Find `CT DO COMMAND` calls that open dialogs and expect to continue after the
   dialog closes; they now return at once.
9. **Documents.** Rebuild charts that existed only as legacy documents, templates or field
   contents, and store them in the new format.
10. **Forms.** Open each form with a chart area; check the area type, button mode for small
    areas (`CT SET ENTERABLE`), and save documents in code before the form closes.
11. **Printing.** Check `CT PRINT` and `CT PRINT MERGE` with your printers and 4D's print
    options; on Windows, set the legacy printing layer for form printing.
12. **Client/server.** Check where templates are saved (area properties 0 and 1).
13. **Compare.** Put each rebuilt chart beside its reference picture.
14. **Optional:** move methods to ChartKit, adopt the extension options, move chart rendering
    for reports to preemptive processes.

## Troubleshooting and FAQ

See also the manual's [troubleshooting chapter](../manual/08-troubleshooting.md) and its
[error codes](../manual/reference/errors.md).

**`CT OPEN DOCUMENT` gives error 17.**
The file is a legacy binary document (or isn't a chart document). It can't be read; rebuild the
chart ([Legacy documents and templates](#legacy-documents-and-templates)).

**`CT FIELD TO AREA` shows a flat picture instead of a chart.**
The field was written by the legacy plugin (or holds another picture). Only pictures made by
this plugin come back as charts: rebuild the chart and store it again with `CT AREA TO FIELD`.

**An area on a form shows a button with the variable's name.**
Button mode: the area is narrower than 300 or shorter than 150 points. Click it for the full window, make the area
larger, or call `CT SET ENTERABLE(area; mode; 1)` to show the document at any size.

**`CT DO COMMAND` returns error 4.**
The command needs an area on a form (dialogs, Full Window, Save as Template), there is no
chart selected for a chart dialog, or the item is unavailable. `CT MENU STATUS` tells whether a
command is available.

**My code reads a dialog's result right after `CT DO COMMAND`, and gets the old value.**
Panels return at once. Read the result later, for example when the user validates the form.

**`CT SET CHART TYPE` or `CT Chart arrays` gives error 29 or 30 with a new chart type.**
The new types read the data through a convention: bubbles need series in pairs (Y and size), a
waterfall one series, a stock chart 2 to 4 series. An existing chart stays as it was.

**Text shows in a different font.**
Font numbers changed; use names (`CT Font number("Helvetica")`). If the font isn't installed,
the default face is used.

**Colours are wrong or black.**
Check how the colour value is made: `CT RGB to color` expects 16-bit components, so
`CT RGB to color(255; 0; 0)` is black. Use 65535 for full intensity, or `0x00FF0000`.
In ChartKit v0.1.0, `"#RRGGBB"` and `{red; green; blue}` have this bug; see the note under
sample 2.

**A form prints with an empty chart on Windows.**
Call `SET PRINT OPTION(Legacy printing layer option; 1)` before printing.

**`CT PRINT` returns 20 or 59.**
20: the user cancelled the print dialog. 59: no printer is available.

**`CT GET CHART OPTIONS` returns 40 elements.**
An extension option is set (elements 21-40). Size your array from the result.

**A command fails in a preemptive process.**
It isn't thread-safe (records, fields, printing, the clipboard, dialogs, event callbacks).
Check the *Preemptive* column of [commands.md](commands.md), or run it in a cooperative process.

**The interface is in the wrong language.**
It follows 4D's language. Set it with `CT SET AREA PROPERTY(area; 100; n)` (1 English,
2 Japanese, 3 French, 4 German, 5 Spanish, 0 to follow 4D), or `$area.language("en")`.

**Can I keep the legacy plugin and this one in the same project?**
No: both declare the same commands. Keep the legacy plugin in the old 4D version only.

**Does ChartKit replace the commands?**
No. The commands are the documented base; ChartKit calls them. Use either, or both on the same
area through `.ref`.

**Can I convert legacy documents automatically?**
Not today. There is no published format and no sample files to test against. Rebuild them, by
code where you can.

## How the samples are tested

The "after" samples, with their "before" twins, are the method `test_migration` of the test
project `Chart/Chart-test` (records: `test_migration_records`, run in a second tool4d with a
data file). It runs in `test_all`:

```bash
"/Applications/4D 21.3 LTS (100719)/tool4d.app/Contents/MacOS/tool4d" --dataless --opening-mode interpreted --startup-method=test_all "--project=$PWD/Chart/Chart-test/Project/Chart.4DProject"
```

The chart images are written by `migration_images` (tool4d, `--startup-method=migration_images`)
and the editor screenshots by `migration_shots` (in 4D, `--user-param migration_shots`). The
[image manifest](images/MANIFEST.md) lists where each image comes from. The command table is
regenerated with `python3 tools/gen_migration_table.py` (`--check` verifies it).
