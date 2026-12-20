# The ChartKit classes

![](images/art/chartkit.webp)

ChartKit is a 4D component that wraps the `CT` commands in classes, in the `cs.Chart`
namespace. With it, you pass collections and entity selections instead of arrays, use names
instead of codes, chain calls, and check errors once at the end. The commands stay available
underneath: `$area.ref` is an ordinary area reference.

Install `ChartKit.4dbase` in your project's `Components` folder, beside the plugin
([Getting started](01-getting-started.md#install-from-the-release)).

## A first chart

<!-- BEGIN sample manual_chartkit_first -->
<a id="sample-chartkit-first"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area : cs.Chart.Area
var $chart : cs.Chart.Chart
$area:=cs.Chart.Area.new()  // an offscreen area
$chart:=$area.chart("column"; {categories: ["Q1"; "Q2"; "Q3"; "Q4"]; \
series: [{name: "North"; values: [120; 150; 140; 180]}; {name: "South"; values: [90; 110; 130; 120]}]})
$chart.options({palette: "colorblind"; cornerRadius: 4}) \
.legend(True; "bottom") \
.title("values"; "Units sold") \
.values("outsideTop"; "###0")
$area.save($folder.file("chartkit-first.png"))
If (Not($area.ok))
	// $area.errors: a collection of {code; message; command}
End if
$area.close()
```
<!-- END sample -->

![The chart this code makes](images/charts/chartkit-first.png)

- `cs.Chart.Area.new()` makes an offscreen area; `cs.Chart.Area.new(chartArea)` wraps the area
  of a form (pass its variable).
- `$area.chart(type; data)` makes a chart from a collection of categories and a collection of
  series, each with a name and a collection of values. It returns a `cs.Chart.Chart`.
- Setters return the object, so calls chain. A long chain can be split over lines with `\`.
- `$area.save(file)` chooses the format from the file's extension: `.png`, `.jpg`, `.pdf`,
  `.svg`, or the native document for any other extension.

## Errors

A call that fails does not throw. It adds `{code; message; command}` to the area's `errors`
collection and the chain carries on, so you can check once with `ok`:

<!-- BEGIN sample manual_chartkit_errors -->
<a id="sample-chartkit-errors"></a>

```4d
var $area : cs.Chart.Area
var $error : Object
$area:=cs.Chart.Area.new()
$area.chart("column"; {categories: []; series: []})  // no categories: CT Chart arrays fails
$area.size(9000; 9000)  // too large: CT SET DOCUMENT SIZE fails
For each ($error; $area.errors)
	// $error.command, $error.code, $error.message
End for each
$area.errors:=[]  // start again; $area.ok is True
$area.close()
```
<!-- END sample -->

## cs.Chart.Area

| Member | Description |
|---|---|
| `new()`, `new(ref)` | An offscreen area, or the area of a form whose reference you pass. |
| `.ref` | The area reference the commands take. |
| `.offscreen` | True for an area made by `new()` without a reference. |
| `.errors`, `.ok` | The failed calls since the area was made; `ok` is true when there are none. Assign `[]` to `errors` to start again. |
| `.chart(type; data; size)` → `cs.Chart.Chart` | A chart from `{categories: [...]; series: [{name; values: [...]}]}`. `type` is a code or a name ([cs.Chart.Type](#cscharttype-and-cschartstyle)). `size` as `CT Chart arrays` (1 by default). A `Null` value, or a missing one at the end of a series, is drawn as 0. |
| `.chartFromEntities(type; selection; category; values; series)` → `cs.Chart.Chart` | A chart from an entity selection: one category per distinct value of the `category` attribute, in the order met; one series per attribute in `values` (a name or a collection of names), or, with `series`, one series per distinct value of that attribute. Values are summed. |
| `.text(text; left; top; right; bottom)` → `cs.Chart.Shape` | A text object. |
| `.rectangle(left; top; right; bottom; corner)` → `cs.Chart.Shape` | A rectangle; `corner` is the corner radius. |
| `.oval(left; top; right; bottom)` → `cs.Chart.Shape` | An oval. |
| `.line(x1; y1; x2; y2; arrows)` → `cs.Chart.Shape` | A line; `arrows` 0 none, 1 start, 2 end, 3 both. |
| `.count(scope)` | The number of objects: all (-1, the default) or selected (0). |
| `.clear()` | Removes every object. |
| `.size(width; height)` | The document size in points (up to 3500). |
| `.display(item; show)` | `"menuBar"`, `"chartTools"`, `"objectTools"`, `"scrollBars"`, `"rulers"`, or a display item number, for an area on a form. |
| `.language(code)` | The interface language: `"en"`, `"ja"`, `"fr"`, `"de"`, `"es"`, or `""` to follow 4D. |
| `.open(file)` | Opens a `.4dct` document, or a PNG or SVG made by the plugin, replacing the area's document. |
| `.save(file; format; scope)` | Saves the native document or exports PNG, JPEG, PDF or SVG, by `format` or by the file's extension; `scope` -1 all objects with the default document settings (the default), 0 the selected objects (for a native document: the whole document). |
| `.toBlob(format)` → `4D.Blob` | The document as `"PNG"` (the default), `"JPEG"`, `"PDF"`, `"SVG"` or `"4DCT"`. |
| `.picture()` → `Picture` | The document as a PNG picture with the document inside. |
| `.print(dialog)` | Prints the document, with the print dialog when `dialog` is true. |
| `.close()` | Deletes an offscreen area (an area of a form belongs to its form). |

`size`, `display`, `language`, `open`, `save`, `clear` and `print` return the area, so they chain.

## cs.Chart.Chart

Returned by `chart()` and `chartFromEntities()`. Setters return the chart.

| Member | Description |
|---|---|
| `.area`, `.id` | Its area and its object ID. |
| `.kind` | The type code. |
| `.type(type)` | Changes the type (a code or a name); the type's own options go back to their defaults. |
| `.options(object)` | Sets options by name and keeps the others ([names below](#option-names)). |
| `.legend(show; location)` | Shows or hides the legend; `location` `"topLeft"`, `"bottomLeft"`, `"topRight"`, `"bottomRight"`, `"left"`, `"right"`, `"top"`, `"bottom"` (omitted: unchanged). It also makes the legend vertical. |
| `.title(axis; text)` | An axis title: `axis` `"category"` or `"series"` (below), `"values"` (left, rotated); `""` removes it. |
| `.values(position; format)` | Value labels: `"none"`, `"outsideTop"`, `"outsideBottom"`, `"insideTop"`, `"insideMiddle"`, `"insideBottom"`, `"axis"` (an unknown name gives `"outsideTop"`); the labels show the value; `format` a number format. |
| `.scale(minimum; maximum; step)` | The values axis; `Null` for an automatic minimum, maximum or step. |
| `.color(series; color)` | A series' fill and line colour; series from 1; `color` `"#RRGGBB"`, `{red; green; blue}` (0–255) or a colour value. |
| `.font(part; font; size; style; color)` | The text of `"labels"`, `"titles"` or `"legend"`; an empty font, a size of 0 or a `Null` style or colour leaves that value as it is. |
| `.view(rotation; elevation)` | The view of a 3D chart, 0 to 90 degrees. |
| `.frame(left; top; width; height)` | Moves and sizes the chart, in points. |
| `.update()` | Rebuilds a chart made from records with `CT Chart selection` or `CT Chart data` from the current selection. |

### Option names

| Name | Values | Element |
|---|---|---|
| `horizontal` | Boolean | 1 |
| `stacking` | `"none"`, `"stacked"`, `"proportional"` | 2 |
| `overlap`, `gap` | 0–100 (column, picture) | 3, 4 |
| `points` | Boolean (line) | 3 |
| `startAngle` | degrees (pie) | 1 |
| `logarithmic` | Boolean | 21 |
| `lineShape` | `"straight"`, `"smooth"`, `"step"` | 23 |
| `markers` | `"default"`, `"none"`, `"circle"`, `"square"`, `"diamond"`, `"triangle"` | 24 |
| `trend` | `"none"`, `"linear"`, `"average"` | 25 |
| `averagePeriod` | 2–100 | 26 |
| `donutHole` | 0–90 | 27 |
| `cornerRadius` | 0–20 | 28 |
| `leaderLines` | Boolean | 29 |
| `secondAxis`, `asLines` | a collection of series numbers, from 1 | 30, 31 |
| `palette` | `"default"`, `"classic"`, `"colorblind"`, `"greys"`, `"pastel"` | 32 |
| `element21` ... `element40` | any element by number | |

The names map to the options of [Charts](04-chart-types.md#options); a code works wherever a
name does.

<!-- BEGIN sample manual_chartkit_types -->
<a id="sample-chartkit-types"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area : cs.Chart.Area
var $data : Object
$data:={categories: ["Jan"; "Feb"; "Mar"; "Apr"; "May"]; series: [{name: "Visits"; values: [320; 410; 380; 460; 520]}]}
$area:=cs.Chart.Area.new()
$area.chart(cs.Chart.Type.me.line; $data) \
.options({lineShape: "smooth"; markers: "circle"; trend: "linear"}) \
.color(1; "#1F6FB4") \
.scale(0; 600; 100) \
.font("labels"; "Helvetica"; 11; Null; "#555555") \
.legend(False)
$area.save($folder.file("chartkit-line.png"))
$area.close()
```
<!-- END sample -->

![A smooth line with markers and a linear trend](images/charts/chartkit-line.png)

## cs.Chart.Shape

A text, rectangle, oval or line made by `cs.Chart.Area`. Setters return the shape.

| Member | Description |
|---|---|
| `.area`, `.id` | Its area and its object ID. |
| `.fill(color; pattern)` | The fill; `pattern` 1 none, 2 background, 3 solid (the default), 4–36 patterns, 100–103 gradients. |
| `.line(color; width; pattern)` | The line; `width` in points. |
| `.font(font; size; style; color; justification)` | Text objects: `style` as `cs.Chart.Style.me.textStyle`, `justification` `"left"`, `"center"`, `"right"`. |
| `.frame(left; top; width; height)` | Moves, and sizes when width and height are given. |
| `.bounds` | `{left; top; right; bottom}` in points. |

<!-- BEGIN sample manual_chartkit_shapes -->
<a id="sample-chartkit-shapes"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area : cs.Chart.Area
var $card : cs.Chart.Shape
$area:=cs.Chart.Area.new().size(360; 140)
$card:=$area.rectangle(10; 10; 350; 130; 12).fill("#EEF4FB").line("#1F6FB4"; 1.5)
$area.text("Open tickets"; 30; 28; 330; 52).font("Helvetica"; 16; ["bold"]; "#1F3A5F"; "left")
$area.text("128"; 30; 60; 330; 110).font("Helvetica"; 40; []; "#1F6FB4"; "left")
$area.line(200; 100; 330; 70; 2).line("#2E9E47"; 2)
$area.save($folder.file("chartkit-shapes.png"))
$area.close()
```
<!-- END sample -->

![Shapes and text made with ChartKit](images/charts/chartkit-shapes.png)

## cs.Chart.Type and cs.Chart.Style

Two shared singletons, used through `.me`:

- `cs.Chart.Type.me` has a property per chart type: `area` 1, `column` 2, `picture` 3, `line` 4,
  `scatter` 5, `pie` 6, `polar` 7, `xy` 8, `column3D` 100, `line3D` 101, `area3D` 102,
  `surface3D` 103, `triangle3D` 104, `spike3D` 105. `.code(type)` returns the code of a code or
  a name (`"column"`, `"3D line"`, `"line3D"`, `"XY"`), 0 when unknown.
- `cs.Chart.Style.me.color(value)` makes a colour value from `"#RRGGBB"`, `{red; green; blue}`
  (0–255), `{index}` (1–256, the indexed palette) or a colour value.
  `.font(name)` returns a font number; `.textStyle(style)` a style from a collection of
  `"bold"`, `"italic"`, `"underline"`, `"outline"`, `"shadow"`, or a number.

## Output

<!-- BEGIN sample manual_chartkit_output -->
<a id="sample-chartkit-output"></a>

```4d
var $area : cs.Chart.Area
var $svg; $pdf : 4D.Blob
var $picture : Picture
$area:=cs.Chart.Area.new()
$area.chart("pie"; {categories: ["Yes"; "No"]; series: [{name: "Votes"; values: [64; 36]}]})
$svg:=$area.toBlob("SVG")  // for a web page
$pdf:=$area.toBlob("PDF")  // for a report
$picture:=$area.picture()  // PNG with the document inside, for a picture field
$area.close()
```
<!-- END sample -->

`toBlob` writes a temporary file with `CT SAVE DOCUMENT`, so like that command it runs in a
cooperative process. In a preemptive process, use `picture()`.
