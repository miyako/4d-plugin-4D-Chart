# 4D Chart

English | [日本語](README.ja.md)

A modern, cross-platform replacement for the classic **4D Chart** plugin for macOS (universal
arm64 + x86_64) and Windows (x64). It keeps the original `CT` command language, and replaces
QuickDraw and PICT with Skia rendering and PNG, JPEG, PDF and SVG output.

- **All 115 `CT` commands** of the *4D Chart 2004 Language Reference*. See the
  [compatibility matrix](docs/compatibility.md) for each command's syntax, thread safety and
  any documented difference.
- **14 chart types**: area, column, picture, line, scatter, pie, polar, XY and 3D column, line,
  area, surface, triangle and spike.
- **Offscreen charts** for reports and servers: `CT New offscreen area`, then `CT Area to picture`
  or `CT SAVE DOCUMENT` to PNG, JPEG, PDF or SVG. Most commands are thread-safe and can run in
  preemptive processes.
- **Interactive charts in forms**: add a plugin area of type **Chart** to a form for a chart
  editor with menus, chart and object toolbars, selection, move/resize, text editing and chart
  part selection. Light and dark appearance, high-resolution displays.
- **Unicode** throughout, with font fallback for CJK and emoji. Integer parameters are 32-bit.

Status: version 0.1, not yet released. The interactive area, Japanese text input and printing
(form printing, `CT PRINT`, Page Setup) are tested in real 4D forms on macOS and Windows; on
Windows, printing was checked with Microsoft Print to PDF only. See the
[development plan](docs/PLAN.md) for the verified scope and open gates.

On Windows, 4D prints forms through Direct2D by default, which leaves plugin areas blank. To print
a form that contains a chart area, turn on the GDI printing layer first:
`SET PRINT OPTION(Legacy printing layer option; 1)`.

## Documentation

The [user manual](docs/manual/README.md) covers installation, concepts, the interactive editor,
every chart type, data, export and printing, the ChartKit classes and every command.

To learn by running code, open the [tutorial project](Samples/ChartTutorial/README.md): ten lessons,
each with a live chart and the code that made it.

## Example

```4d
var $area; $chart : Integer
ARRAY TEXT($categories; 2)
ARRAY TEXT($series; 3)
ARRAY REAL($values; 6)  // series-major: n categories × m series
$categories{1}:="Sunnyoaks"
$categories{2}:="Valley"
$series{1}:="1990"
$series{2}:="1992"
$series{3}:="1994"
$values{1}:=1000
$values{2}:=600
$values{3}:=1250
$values{4}:=975
$values{5}:=800
$values{6}:=1100

$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Students")
CT SAVE DOCUMENT($area; System folder(Desktop)+"students.pdf"; "PDF"; -1)
var $picture : Picture
$picture:=CT Area to picture($area; -2)  // PNG that CT PICTURE TO AREA can turn back into a chart
CT DELETE OFFSCREEN AREA($area)
```

## Differences from the original

The main ones (details in the [compatibility matrix](docs/compatibility.md)):

- The color longint is `0x00RRGGBB`. Use `CT RGB to color` and `CT Index to color` as before.
- Pictures are PNG with the chart document embedded, instead of PICT.
- Documents use a versioned JSON format. Legacy 4D Chart binary documents and templates cannot be
  opened ([why, and how to move charts over](docs/legacy-formats.md)).
- `CT PRINT` and `CT PRINT MERGE` print to 4D's current printer (`SET CURRENT PRINTER`), with
  the system print dialog when asked. With 4D's file destination
  (`SET PRINT OPTION(Destination option; 2; path)`) they write the output to that file without a
  dialog (a PDF on macOS; on Windows use Microsoft Print to PDF), and with the PDF file
  destination (3, macOS only) they write the PDF directly.
- Templates work as in the original: File > Save as Template (`CT DO COMMAND(area; 1006)`) saves
  an area's document as `<area name>_` in the database folder, and every new area of that name on
  a form starts with it. In client/server they are kept on the server by default (area properties
  0 and 1). Templates are documents in the new format; legacy binary templates are not read.
- Field and expression references are live: `CT DO COMMAND(area; 6006)` switches between their
  labels and their values.
- The interface (menus, tools, dialogs, `CT MENU STATUS` names) is in English, Japanese, French,
  German or Spanish. It follows 4D's language (`Get database localization`); the extension area
  property 100 chooses one: `CT SET AREA PROPERTY(area; 100; 2)` for Japanese, area -1 for every
  area created afterwards. The non-English texts are drafts awaiting native-speaker review.
- Dialogs are panels drawn inside the area. `CT DO COMMAND` opens one and returns while it is open
  (the original waited for the dialog to close); an offscreen area has none (error 4).

## Building

```bash
git clone --recurse-submodules https://github.com/miyako/4d-plugin-4D-Chart.git
```

```bash
cmake -S Chart -B Chart/build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

```bash
cmake --build Chart/build --config Release --parallel
```

```bash
ctest --test-dir Chart/build -C Release --output-on-failure
```

The plugin is written to `Chart/Chart-test/Plugins`. The configure step downloads the pinned
Skia static libraries ([JetBrains skia-pack](https://github.com/JetBrains/skia-pack) m144) and
checks their SHA-256. On Windows the Visual Studio **ClangCL** toolset is used.

Architecture: [DESIGN.md](DESIGN.md) (specification) and [docs/PLAN.md](docs/PLAN.md) (status).
`Chart/commands.json` is the command inventory; regenerate the manifest, the selector table and
the compatibility matrix with `python3 tools/gen_plugin_tables.py`.

Third-party licenses are in [THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES). `ctest` checks that
the statically linked code matches them.

## Release pipeline

The workflows are generated from the canonical
[native plugin pipeline](docs/plugin-pipeline.md) sources carried in this repository; read
[SKILL.md](SKILL.md) before changing them. The release-facing actions are **Bump version**
(commits `VERSION` only) and **Build** (tests, signs, notarizes and publishes `vVERSION`, with no
version or tag input). The separate unsigned **Build and Test** workflow runs on every push and
pull request. The historical [example](https://github.com/miyako/4d-plugin-template/tree/example)
branch of the template is updated separately and is not a source for these workflows.

## License

MIT for this plugin's code. Third-party components keep their own licenses.
