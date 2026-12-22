# Troubleshooting

![](images/art/troubleshooting.webp)

## Installation

**The `CT` commands are not in the Explorer, or code using them does not compile.**
`Chart.bundle` must be in the `Plugins` folder beside the project's `Project` folder (or in 4D's
own `Plugins` folder), and 4D must be restarted after you add it.

**`cs.Chart` is unknown.** `ChartKit.4dbase` goes in the project's `Components` folder, and it
needs the plugin. A compiled project loads only compiled components; the release's ChartKit is
compiled.

**Code that compiled in interpreted mode is refused by the compiler in a preemptive method.**
Some commands are not thread-safe (records, fields, files, printing, clipboard, interface): see
the "Thread-safe" line of each command in the [reference](reference/README.md), and
[Charts in preemptive processes](06-export-printing.md#charts-in-preemptive-processes).

**"Missing parameter in the plug-in procedure call" when compiling.** The plugin manifest cannot
mark parameters as optional, so omitting a trailing parameter (for example the message of
`CT Error`, or the frequency of `CT SET LABEL ATTRIBUTES`) compiles with this warning; the command
then receives 0 or an empty string, its default.

## Charts

**A command does nothing.** Read `CT Error` right after it: every command sets an error code
instead of raising a 4D error. The [error codes](reference/errors.md) are listed in the reference.
Common causes:

| Error | Usual cause |
|---|---|
| 1 | The area reference is wrong, or the offscreen area was already deleted. |
| 4 | A dialog panel, Save as Template, Go to Full Window or a print merge panel was asked of an offscreen area; or the command is unavailable (nothing selected, wrong chart type, disabled by expert mode); or the command was called in a preemptive process and needs a cooperative one. |
| 12, 13 | The object ID does not exist, or the object is not of the kind the command needs (for example a chart command on a rectangle). |
| 15 | Scope 0 with nothing selected. |
| 27–30 | Empty, or too many (more than 4096 categories or 1024 series). |
| 33, 34, 35 | `CT Chart arrays`: the categories array (33), the values array (34) or the series array (35) has a type the command does not take; 35 also when the values array is shorter than categories × series. |
| 47, 48 | An axis number other than 0 to 3, or a grid other than 0 or 1. |
| 51 | A document size larger than 3500 points. |
| 52 | The part has no such attribute (the fill of an axis), or an option value is out of range. |
| 55 | The command does not apply to this chart type (`CT SET 3D VIEW` on a 2D chart, `CT EXPLODE PIE` on a column chart). |
| 65 | The table has no selected records. |

**The values are in the wrong places.** The values array is filled series after series: all the
values of series 1 (one per category), then all those of series 2. With 4 categories and 2
series, element 5 is series 2, category 1.

**Colours are black or wrong.** `CT RGB to color` takes components from 0 to 65535: multiply
8-bit values (0–255) by 257. ChartKit's `"#RRGGBB"` colours do this for you.

**Setting one option reset others.** `CT SET CHART OPTIONS` applies the whole array, legacy
elements included. Read the options with `CT GET CHART OPTIONS` first, resize the array to 32
or 40 elements if you use the extension block, and change only what you need.

**A legacy option has no visible effect.** Some options of the legacy plugin are stored but not
drawn in this version ([Each type's own options](04-chart-types.md#each-types-own-options)).
Settings of the Tips panel other than on and off are stored too, and the hover tip shows the
series name (a pie slice's category).

**A 3D chart has no legend or value labels.** New 3D charts start with the legend hidden; show
it with `CT SET LEGEND ATTRIBUTES` or Chart > Legend. Value labels are not drawn on 3D, XY and polar charts.

**A font changed after reopening a document.** Documents store font numbers. Fonts outside the
fixed list (Helvetica, Arial, Times New Roman, Courier New, Verdana, Georgia, Menlo, Segoe UI,
Hiragino Sans, Yu Gothic UI, Meiryo) get their number when first used in a session; see
[Colours, patterns, styles and fonts](02-concepts.md#colours-patterns-styles-and-fonts).

**A legacy 4D Chart document or template does not open (error 17).** Documents of the legacy
plugin are in a binary format this version does not read. Rebuild the chart in code, or see the
migration guide.

## The editor

**The area is a button.** An area narrower than 300 or lower than 150 points is shown as a
button that opens the full window. Make the area larger, or call
`CT SET ENTERABLE(area; 1; 1)`.

**There are no menus or tools.** Display items 1, 2 and 3 are off, or the area is not enterable
(`CT SET ENTERABLE(area; 0; ...)` hides them).

**`CT DO COMMAND` returned before the user closed the panel.** Dialog panels are drawn inside the
area, and `CT DO COMMAND` returns while they are open. React to the result in an event method
(`CT ON EVENT`) or when the user acts next.

**Paste Field, New chart and Print Merge are disabled.** They need a database with tables.

**Keyboard shortcuts in the Edit menu.** The editor's Edit menu shows the usual shortcuts; in a
4D application, Undo, Redo, Cut, Copy, Paste, Clear and Select All reach the area through 4D's
own Edit menu, so that menu must have those items with their shortcuts.

**The document closes with the form and changes are lost.** The save alert applies only to New
and Open. Save the document when the form closes, with `CT SAVE DOCUMENT` or
`CT AREA TO FIELD`.

## Printing

**A form prints the chart area blank on Windows.** Turn on 4D's GDI printing layer first:
`SET PRINT OPTION(Legacy printing layer option; 1)`.

**`CT PRINT` returns error 20 or 59.** 20: the user cancelled the print dialog. 59: no printer
is available.

**Printing to a PDF file without a dialog.** Use 4D's file destination,
`SET PRINT OPTION(Destination option; 2; path)` (macOS: a PDF; Windows: the output of the current
printer, a PDF with Microsoft Print to PDF), or on macOS the PDF destination 3. Restore the
previous destination afterwards.

**The page is cut or the chart is small.** Without Page Setup the page is the document's size.
Use File > Page Setup (`CT DO COMMAND(area; 1008)`) to print on a sheet with margins, or set the
document size to the area you want to print.

## Getting help

- [Command reference](reference/README.md) and [compatibility matrix](../compatibility.md).
- Issues: [github.com/miyako/4d-plugin-4D-Chart/issues](https://github.com/miyako/4d-plugin-4D-Chart/issues).
  Include the plugin version, 4D version, platform, the code that fails and the value of
  `CT Error`.
