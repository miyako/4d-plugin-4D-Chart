# Getting started

![](images/art/getting-started.webp)

This chapter installs 4D Chart, makes a chart in code and saves it as a picture, then puts an
editable chart on a form.

## What you need

- 4D 21 LTS (tested with 4D 21.2 and 21.3), on macOS (Apple silicon or Intel) or Windows (x64).
- A 4D project. 4D Chart works in interpreted and compiled projects, in 4D, 4D Server and
  tool4d. Offscreen charts (charts made in code) also work in preemptive processes.

## Install from the release

1. Download the release from the
   [v0.1.0 release page](https://github.com/miyako/4d-plugin-4D-Chart/releases/tag/v0.1.0):
   `Chart-0.1.0.zip` (or `Chart-0.1.0.dmg` on macOS) and `SHA256SUMS`.
2. Check the download against `SHA256SUMS`, for example on macOS:

   ```bash
   shasum -a 256 -c SHA256SUMS --ignore-missing
   ```

   On Windows, use `Get-FileHash Chart-0.1.0.zip -Algorithm SHA256` in PowerShell and compare it
   with the line in `SHA256SUMS`. The macOS build is signed with a Developer ID and notarized; the
   Windows build is Authenticode signed.
3. Unzip it. It holds two things you install, and the licences:

   | Item | What it is | Where it goes |
   |---|---|---|
   | `Chart.bundle` | The plugin, for macOS (universal) and Windows (x64) in one bundle. | The `Plugins` folder of your project, beside its `Project` folder (create it if needed). |
   | `ChartKit.4dbase` | The ChartKit component, compiled: classes in the `cs.Chart` namespace. Optional. | The `Components` folder of your project, beside `Project`. |

   ```text
   MyApp/
     Components/
       ChartKit.4dbase
     Plugins/
       Chart.bundle
     Project/
       MyApp.4DProject
   ```

4. Restart 4D and open the project. The `CT` commands appear in the Explorer under the
   **4D Chart** themes, and the chart type constants (`CT Column chart` and so on) under
   **4D Chart Types**.

ChartKit needs the plugin; the plugin does not need ChartKit. A compiled project loads only
compiled components, which is what the release contains.

## A first chart in code

A chart lives in an *area*. An *offscreen area* is one you make in code, with no window: you
fill it, save or print it, and delete it. This method makes a column chart of units sold by two
regions over four quarters and saves it as a PNG file on the desktop.

<!-- BEGIN sample manual_first_chart -->
<a id="sample-first-chart"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart : Integer
ARRAY TEXT($quarters; 4)
ARRAY TEXT($regions; 2)
ARRAY REAL($units; 8)  // 4 quarters x 2 regions, one region after the other
$quarters{1}:="Q1"
$quarters{2}:="Q2"
$quarters{3}:="Q3"
$quarters{4}:="Q4"
$regions{1}:="North"
$regions{2}:="South"
$units{1}:=120  // North, Q1 to Q4
$units{2}:=150
$units{3}:=140
$units{4}:=180
$units{5}:=90  // South, Q1 to Q4
$units{6}:=110
$units{7}:=130
$units{8}:=120

$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $quarters; $regions; $units)  // 2: column chart
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Units sold")  // values axis title, left, rotated
CT SAVE DOCUMENT($area; $folder.file("first-chart.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

![The chart this code makes](images/charts/first-chart.png)

What happened:

- `CT New offscreen area` returned the area's reference, a number every other command takes.
- `CT Chart arrays` made the chart from three arrays: the category labels (one per quarter),
  the series names (one per region) and the values. The values array holds all the values of
  the first series, then all the values of the second, and so on: with 4 categories and 2 series
  it has 8 elements. The second parameter is the chart type (2, a column chart; the constant
  `CT Column chart` has the same value), the third the chart's size (1, the default frame).
- `CT SET TITLE ATTRIBUTES` gave the values axis (axis 2) a title on the left (position 2),
  rotated (orientation 3).
- `CT SAVE DOCUMENT` wrote the area's objects (scope -1) as PNG. The same command writes JPEG,
  PDF, SVG or the native document format.
- `CT DELETE OFFSCREEN AREA` freed the area.

With the ChartKit component, the same chart is a few chained calls; see
[The ChartKit classes](07-chartkit.md).

## A chart on a form

On a form, a chart area is an editor: users can select the chart, change its type, edit titles,
add text and shapes, and print.

1. In the Form editor, add a **Plug-in Area** object and set its **Plug-in kind** to
   **4D Chart** (`%Chart`). Give it a variable name, for example `chartArea`, and make it large
   enough: an area smaller than 300 × 150 points is shown as a button that opens the chart in
   a window (see [Button mode](03-editor.md#button-mode-and-full-window)).
2. Select the **On Load** event for the form, and fill the area in the form method. The area's
   variable holds the area's reference:

<!-- BEGIN sample manual_form_area -->
<a id="sample-form-area"></a>

```4d
// The form method of a form with a plug-in area of type "4D Chart" named chartArea
var $area; $chart : Integer
// Form event code=On Load:
$area:=chartArea  // the area's variable holds its reference
ARRAY TEXT($months; 3)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 3)
$months{1}:="Jan"
$months{2}:="Feb"
$months{3}:="Mar"
$series{1}:="Visits"
$values{1}:=320
$values{2}:=410
$values{3}:=380
$chart:=CT Chart arrays($area; 4; 1; $months; $series; $values)  // 4: line chart
CT SET DISPLAY($area; 9; 1)  // show the rulers
```
<!-- END sample -->

3. Run the form. The chart appears with the menu bar and tools above it:

![A chart area on a form](images/editor/editor-overview.png)

An area on a form belongs to its form: you do not delete it. Its document is lost when the form
closes, unless you save it, for example in a picture field with `CT AREA TO FIELD`
([Working with data](05-data.md#documents-in-records)) or in a file with `CT SAVE DOCUMENT`.

## Next steps

- [Concepts](02-concepts.md) explains areas, documents, objects and scopes, which every command uses.
- [Charts](04-chart-types.md) shows every chart type and how to style it.
- [The interactive editor](03-editor.md) describes what users can do in a chart area.
