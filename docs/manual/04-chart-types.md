# Charts

![](images/art/chart-types.webp)

This chapter shows the 14 chart types and everything you can change on a chart: its options,
axes and scales, labels, titles, legend, value labels, colours and, for 3D charts, the view.

## The chart types

Every image below is the same data (six categories, three series) drawn by the plugin with
each type, by this loop:

<!-- BEGIN sample manual_gallery -->
<a id="sample-gallery"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart; $i : Integer
var $type : Integer
ARRAY TEXT($categories; 6)
ARRAY TEXT($series; 3)
ARRAY REAL($values; 18)
For ($i; 1; 6)
	$categories{$i}:=String($i*10)
End for
$series{1}:="North"
$series{2}:="South"
$series{3}:="West"
For ($i; 1; 18)
	$values{$i}:=[12; 15; 14; 18; 16; 20; 9; 11; 13; 12; 15; 14; 6; 8; 11; 14; 13; 17][$i-1]
End for
$area:=CT New offscreen area
CT SET DOCUMENT SIZE($area; 420; 280)
For each ($type; [1; 2; 3; 4; 5; 6; 7; 8; 100; 101; 102; 103; 104; 105])
	$chart:=CT Chart arrays($area; $type; 3; $categories; $series; $values)  // 3: the whole document
	CT SAVE DOCUMENT($area; $folder.file("type-"+String($type)+".png").platformPath; "PNG"; $chart)
	CT SELECT($area; $chart; 1)
	CT DO COMMAND($area; 2006)  // Edit > Clear: delete the chart before the next one
End for each
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

| Code | Constant | Type | Draws |
|---|---|---|---|
| 1 | `CT Area chart` | Area | Each series as a filled area. |
| 2 | `CT Column chart` | Column | A bar per series in each category. |
| 3 | `CT Picture chart` | Picture | Columns filled with a picture per series (`CT SET CHART PICTURE`). |
| 4 | `CT Line chart` | Line | A line per series through the categories. |
| 5 | `CT Scatter chart` | Scatter | Points only, per category. |
| 6 | `CT Pie chart` | Pie | A pie per series; the slices are categories. |
| 7 | `CT Polar chart` | Polar | A radar: a spoke per category, a closed shape per series. |
| 8 | `CT XY chart` | XY | Points at numeric X (the categories) and Y (the values). |
| 100 | `CT 3D column chart` | 3D column | Columns in rows, one row per series. |
| 101 | `CT 3D line chart` | 3D line | A ribbon per series. |
| 102 | `CT 3D area chart` | 3D area | A solid area per series. |
| 103 | `CT 3D surface chart` | 3D surface | A surface over categories and series (two of each at least). |
| 104 | `CT 3D triangle chart` | 3D triangle | A triangle per value. |
| 105 | `CT 3D spike chart` | 3D spike | A spike per value. |

| Area (1) | Column (2) | Picture (3) |
|---|---|---|
| ![Area](images/charts/type-1.png) | ![Column](images/charts/type-2.png) | ![Picture](images/charts/type-3.png) |
| **Line (4)** | **Scatter (5)** | **Pie (6)** |
| ![Line](images/charts/type-4.png) | ![Scatter](images/charts/type-5.png) | ![Pie](images/charts/type-6.png) |
| **Polar (7)** | **XY (8)** | **3D column (100)** |
| ![Polar](images/charts/type-7.png) | ![XY](images/charts/type-8.png) | ![3D column](images/charts/type-100.png) |
| **3D line (101)** | **3D area (102)** | **3D surface (103)** |
| ![3D line](images/charts/type-101.png) | ![3D area](images/charts/type-102.png) | ![3D surface](images/charts/type-103.png) |
| **3D triangle (104)** | **3D spike (105)** | |
| ![3D triangle](images/charts/type-104.png) | ![3D spike](images/charts/type-105.png) | |

Notes on the types:

- **Picture** charts look like column charts until you give each series a picture:
  `CT SET CHART PICTURE(area; chart; 8; series × 100; picture)`. By default (option 8 = 2)
  the picture is repeated along each bar; set options 7 and 8 to 1 to stretch it instead.
- **Pie** charts draw every series as its own pie, side by side, with the series name under
  each when there are several. Slices start at 12 o'clock and run clockwise.
- **XY** charts take their X values from the categories array when it is numeric or a date
  array; with text categories, X is 1, 2, 3... (as in the gallery). Points are joined in the
  order of the arrays.
- **Polar** charts measure values from the centre; rings are drawn at every major tick.
- `CT SET CHART TYPE` changes a chart's type; the type's own options go back to their defaults,
  and the extension options are kept.

### Choosing a type

| To show | Use |
|---|---|
| Amounts compared across categories | Column (horizontal with option 1 = 1 when labels are long) |
| A trend over time | Line, or Area to stress the total |
| Parts of a whole | Pie (with a hole for a donut), or a stacked proportional column |
| A relation between two measures | XY, with a regression line |
| Several measures per item | Polar |
| A table of values by two dimensions | 3D column or 3D surface |

## Options

`CT SET CHART OPTIONS` takes an integer array. Elements 1 to 8 mean different things for each
type; elements 21 to 40 are the **extension block**, the same for every type. Get the current
options first and change only what you need, because the whole array is applied:

<!-- BEGIN sample manual_column_options -->
<a id="sample-column-options"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart : Integer
ARRAY TEXT($months; 6)
ARRAY TEXT($series; 2)
ARRAY REAL($values; 12)
var $i : Integer
For ($i; 1; 6)
	$months{$i}:=["Jan"; "Feb"; "Mar"; "Apr"; "May"; "Jun"][$i-1]
End for
$series{1}:="Revenue"
$series{2}:="Margin %"
For ($i; 1; 6)
	$values{$i}:=100+(20*$i)  // revenue
	$values{6+$i}:=18+$i  // margin, in percent
End for
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $months; $series; $values)
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)  // the type's own options, kept as they are
ARRAY INTEGER($options; 32)
$options{28}:=4  // rounded column corners, 4 points
$options{30}:=2  // series 2 on the second values axis (bit 1)
$options{31}:=2  // and drawn as a line over the columns
$options{24}:=2  // circle markers
$options{32}:=2  // colour-blind safe palette
CT SET CHART OPTIONS($area; $chart; $options)
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Revenue (k€)")
CT SET TITLE ATTRIBUTES($area; $chart; 3; 4; 2; "Margin (%)")  // axis 3: the second values axis
CT SET LEGEND ATTRIBUTES($area; $chart; 1; 0; 0; 0; 8; 0; 0)  // shown, horizontal, at the bottom
CT SAVE DOCUMENT($area; $folder.file("combination.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

![A combination chart: revenue in columns, margin as a line on the second axis](images/charts/combination.png)

### Each type's own options

| Type | Element: meaning (default) |
|---|---|
| Area, Scatter | 1: orientation, 0 vertical, 1 horizontal (0). 2: stacking, 0 none, 1 stacked, 2 stacked proportional (0). |
| Column | 1 and 2 as above. 3: overlap of the bars, 0–100 % (0). 4: gap between groups, 0–100 % (30). |
| Line | 1 and 2 as above. 3: show points, 0 or 1 (1). |
| Picture | 1 to 4 as Column. 5, 6: horizontal and vertical alignment (1, 2). 7, 8: horizontal and vertical display, 0 clipped, 1 stretched, 2 repeated (1, 2). |
| Pie | 1: start angle in degrees, clockwise from 12 o'clock (0). |
| Polar | none. |
| XY | 1: points, 0 none, 1 circles, 2 squares, 3 stars (1). 2: lines, 0 none, 1 straight, 2 arrows (1). 3: regression line, 0 or 1 (0). |
| 3D column | 1, 2: what the category and series percentages measure (0, 0). 3: category width % (70). 4: series depth % (70). 5: sides, 0 all, 1 tops only (0). |
| 3D line, 3D area | 1: what the series percentage measures (0). 2: series depth % (70). |
| 3D surface | 1: sides (0). |
| 3D triangle | 1: flipped, 0 or 1 (0). 2: plot zero values, 0 or 1 (0). 3: what the series percentage measures (0). 4: series depth % (70). |
| 3D spike | 1: spike head, 0 oval, 1 square (0). |

The editor's Options panel shows the same settings by name. Some legacy settings are stored but
change nothing in this version: picture alignment (5, 6) and "clipped"; options 1 and 2 of 3D
column charts; option 1 of 3D line, 3D area and 3D surface charts; option 3 of 3D triangle charts.

### The extension block (21–40)

| Element | Meaning | Values | Types |
|---|---|---|---|
| 21 | Logarithmic values axis | 0 linear, 1 base 10 | area, column, line, scatter, picture, XY |
| 22 | Logarithmic second values axis | 0, 1 | charts with series on axis 3 |
| 23 | Line shape | 0 straight, 1 smooth, 2 steps | line, area, XY |
| 24 | Point markers | 0 default, 1 none, 2 circle, 3 square, 4 diamond, 5 triangle | line, scatter, area (2–5) |
| 25 | Trend line per series | 0 none, 1 linear regression, 2 moving average | area, column, line, scatter |
| 26 | Moving average period | 0 (3), or 2–100 | with 25 = 2 |
| 27 | Pie hole (donut) | 0–90 % of the radius | pie |
| 28 | Column corner radius | 0–20 points | column |
| 29 | Pie leader lines | 0, 1 | pie |
| 30 | Series on the second values axis | bit mask: bit *n* − 1 for series *n* (1–31) | area, column, line, scatter |
| 31 | Series drawn as lines | bit mask, as 30 | column |
| 32 | Series colours | 0 default, 1 classic Macintosh, 2 colour-blind safe, 3 greys, 4 pastel | all |

Elements 9 to 20 and 33 to 40 are unused. A value out of range gives error 52 and changes
nothing. `CT GET CHART OPTIONS` returns the type's own elements, or 40 elements once an
extension element has a non-zero value. Series on the second axis and series drawn as lines are never stacked.

## Axes and scales

A 2D chart has a **category axis** (axis 0), a **values axis** (axis 2) and, when option 30 puts
series on it, a **second values axis** (axis 3), drawn on the far side. 3D charts have three:
category (0), series (1) and values (2). An XY chart's axis 0 is its numeric X axis.

<!-- BEGIN sample manual_axes -->
<a id="sample-axes"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart : Integer
ARRAY TEXT($years; 5)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 5)
var $i : Integer
For ($i; 1; 5)
	$years{$i}:=String(2021+$i)
	$values{$i}:=[1250; 1980; 2430; 2210; 3120][$i-1]
End for
$series{1}:="Orders"
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $years; $series; $values)
CT SET REAL SCALE($area; $chart; 0; 0; 0; 1; 0; 3500; 500; 0)  // 0 to 3500, a tick every 500
CT SHOW GRID LINES($area; $chart; 2; 1; 1)  // values axis, major grid, shown
CT SET LABEL ATTRIBUTES($area; $chart; 2; 2; 0; "###,##0")  // values labels on the left
CT SET VALUE ATTRIBUTES($area; $chart; 1; 1; 0; "###,##0")  // values above the columns
CT SET TITLE ATTRIBUTES($area; $chart; 0; 3; 0; "Year")  // category axis title, below
CT SET LEGEND ATTRIBUTES($area; $chart; 0; -1; -1; -1; -1; 0; 0)  // no legend for one series
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 100; 100; CT RGB to color(0x1F*257; 0x6F*257; 0xB4*257))  // series 1, gradient
CT SAVE DOCUMENT($area; $folder.file("axes.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

![Scale, grid lines, labels, value labels, a title and a gradient fill](images/charts/axes.png)

- **Scale.** `CT SET REAL SCALE` sets the values axis: for the minimum, maximum, major and minor
  steps, a flag (1 automatic, 0 fixed) and a value. `CT SET X REAL SCALE` does the same for the X
  axis of an XY chart, and `CT SET X DATE SCALE` for its X axis when the categories are dates.
  The second values axis is always automatic. Automatic scales choose round numbers and, for
  columns, areas, pictures, polar and 3D charts, include 0.
- **Ticks and direction.** `CT SET AXIS ATTRIBUTES`: minor and major tick marks (0 none,
  1 inside, 2 outside, 3 cross), where the category axis crosses the values axis, and reverse
  order.
- **Grid lines.** `CT SHOW GRID LINES(area; chart; axis; grid; show)`, grid 1 major, 0 minor.
- **Labels.** `CT SET LABEL ATTRIBUTES`: position (0 none, 1 top, 2 left, 3 bottom, 4 right),
  orientation (0 normal, 1 vertical, 2 rotated right, 3 rotated left, 4 staggered, 5 wrapped),
  a number format, and for the category and series axes how often to label (1 every category,
  *n* one in *n*, -1 automatic).
- **Formats.** Number formats use `#` and `0`, `,` for thousands and `.` for decimals, with any
  text before or after: `###,##0`, `$###,##0.00`, `0.0%` (the `%` multiplies by 100). Date
  formats: `##/##/##`, `ISO` (year-month-day), `Month` (for example "Jan 2026").
- **Logarithmic axes**: option 21 (axis 2) and 22 (axis 3). Values of 0 or less are not drawn.

## Titles, legend and value labels

- **Axis titles.** `CT SET TITLE ATTRIBUTES(area; chart; axis; position; orientation; text)`.
  A chart has axis titles only; for a heading above the chart, add a text object.
- **Legend.** `CT SET LEGEND ATTRIBUTES`: shown or not, vertical (1) or horizontal, reversed,
  the key after the text, and the location: 1 top left, 2 bottom left, 3 top right, 4 bottom
  right, 5 left, 6 right (the default), 7 top, 8 bottom, or 0 with an offset from the chart's
  top-left corner. The legend lists the series (the categories for a pie).
  `CT SET LEGEND TEXT` replaces one item's text. New 3D charts have no legend.
- **Value labels.** `CT SET VALUE ATTRIBUTES(area; chart; position; display; orientation; format)`:
  position 0 none, 1 outside top, 2 outside bottom, 3 inside top, 4 inside middle, 5 inside
  bottom, 6 on the axis (drawn like 4), 8 left, 9 right, 10 under (8 to 10 on vertical
  charts only); display 1 value, 2 percentage, 3 category, 4 value and
  percentage, 5 category and percentage. 3D, XY and polar charts do not draw value labels.

<!-- BEGIN sample manual_pie -->
<a id="sample-pie"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart : Integer
ARRAY TEXT($sources; 4)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 4)
$sources{1}:="Search"
$sources{2}:="Direct"
$sources{3}:="Social"
$sources{4}:="Email"
$series{1}:="Visits"
$values{1}:=46
$values{2}:=27
$values{3}:=17
$values{4}:=10
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 6; 1; $sources; $series; $values)
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)
ARRAY INTEGER($options; 32)
$options{27}:=45  // a hole of 45% of the radius: a donut
$options{29}:=1  // leader lines to labels outside the slices
CT SET CHART OPTIONS($area; $chart; $options)
CT SET VALUE ATTRIBUTES($area; $chart; 1; 5; 0; "")  // outside, "category (percentage)"
CT EXPLODE PIE($area; $chart; 1; 8)  // pull the first slice out by 8% of the radius
CT SAVE DOCUMENT($area; $folder.file("donut.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

![A donut with leader lines and an exploded slice](images/charts/donut.png)

## Chart parts

The chart attribute commands (`CT SET CHART FILL ATTRIBUTES`, `CT SET CHART LINE ATTRIBUTES`,
`CT SET CHART TEXT ATTRIBUTES` and their GET versions) take a part type and a *part specifics*
value:

| Part type | Part | Part specifics | Attributes |
|---|---|---|---|
| 1 | Plot area; 3D walls | 2D: any. 3D: 1 back wall, 2 side wall, 3 floor | fill, line (3D walls: fill) |
| 2 | Legend | any | fill, line, text |
| 3 | Axis | the axis: 0, 1, 2 or 3 | line, label text |
| 4 | Axis labels | the axis | text |
| 5 | Axis title | the axis | text |
| 6 | Major grid lines | the axis | line |
| 7 | Minor grid lines | the axis | line |
| 8 | Series (pie: a slice, by category) | series × 100 | fill, line, value label text |
| 9 | Value labels | series × 100 | text |
| 10 | Trend line (option 25) | series × 100 | line |
| 13 | Pie leader lines (option 29) | any | line |

A part without the attribute asked for gives error 52. `CT GET CHART PART` returns the part a
user last clicked in an area on a form.

<!-- BEGIN sample manual_chart_part -->
<a id="sample-chart-part"></a>

```4d
var $area; $chart; $pattern; $color; $font; $size; $style : Integer
ARRAY TEXT($categories; 2)
ARRAY TEXT($series; 2)
ARRAY REAL($values; 4)
$categories{1}:="A"
$categories{2}:="B"
$series{1}:="2025"
$series{2}:="2026"
$values{1}:=3
$values{2}:=5
$values{3}:=4
$values{4}:=6
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 200; 3; CT Index to color(216))  // part 8: series 2 (2 x 100)
CT SET CHART TEXT ATTRIBUTES($area; $chart; 4; 0; -1; 11; 2; -1)  // part 4: category labels, 11 pt italic
CT SET CHART LINE ATTRIBUTES($area; $chart; 3; 2; 3; CT Index to color(250); 0.5)  // part 3: values axis line
CT GET CHART FILL ATTRIBUTES($area; $chart; 8; 200; $pattern; $color)
CT GET CHART TEXT ATTRIBUTES($area; $chart; 4; 0; $font; $size; $style; $color)
```
<!-- END sample -->

## Colours

New series take their colours from a palette, chosen with option 32. A colour you set yourself
stays when you change the palette.

| Option 32 | Palette (first colours) |
|---|---|
| 0 | Default: #1F6FB4, #E87A1E, #2E9E47, #CF2E2E, #8A5CB8, #8C564B, #D967B5, #7F7F7F, #B5B822, #17B0C4 |
| 1 | Classic Macintosh: #DD0806, #1FB714, #0000D4, #FCF305, #F20884, #02ABEA... |
| 2 | Colour-blind safe (Okabe and Ito): #E69F00, #56B4E9, #009E73, #F0E442, #0072B2, #D55E00, #CC79A7... |
| 3 | Greys |
| 4 | Pastel |

Each palette has ten colours, repeated when there are more series. A gradient fill (pattern 100
to 103) on a series shades it from a lighter tint to its colour.

## XY charts

<!-- BEGIN sample manual_xy -->
<a id="sample-xy"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart; $i : Integer
ARRAY REAL($x; 8)  // numeric categories are the X values
ARRAY TEXT($series; 1)
ARRAY REAL($y; 8)
For ($i; 1; 8)
	$x{$i}:=$i*1.5
	$y{$i}:=[2.1; 3.9; 4.2; 6.8; 7.1; 8.9; 10.4; 11.2][$i-1]
End for
$series{1}:="Measurements"
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 8; 1; $x; $series; $y)  // 8: XY chart
ARRAY INTEGER($options; 3)
$options{1}:=1  // circles
$options{2}:=0  // no connecting lines
$options{3}:=1  // regression line
CT SET CHART OPTIONS($area; $chart; $options)
CT SET X REAL SCALE($area; $chart; 0; 0; 0; 1; 0; 14; 2; 0)
CT SET TITLE ATTRIBUTES($area; $chart; 0; 3; 0; "Dose (mg)")
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Response")
CT SAVE DOCUMENT($area; $folder.file("xy.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

![An XY chart with a regression line](images/charts/xy.png)

## 3D charts

<!-- BEGIN sample manual_3d -->
<a id="sample-3d"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart; $i : Integer
ARRAY TEXT($quarters; 4)
ARRAY TEXT($regions; 3)
ARRAY REAL($values; 12)
For ($i; 1; 4)
	$quarters{$i}:="Q"+String($i)
End for
$regions{1}:="North"
$regions{2}:="South"
$regions{3}:="West"
For ($i; 1; 12)
	$values{$i}:=[12; 15; 14; 18; 9; 11; 13; 12; 6; 8; 11; 14][$i-1]
End for
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 100; 1; $quarters; $regions; $values)  // 100: 3D column chart
CT SET 3D VIEW($area; $chart; 35; 25)  // rotation and elevation, in degrees (0 to 90)
CT SET CHART FILL ATTRIBUTES($area; $chart; 1; 3; 3; CT Index to color(246))  // part 1, 3: the floor
CT SET LEGEND ATTRIBUTES($area; $chart; 1; -1; -1; -1; 6; 0; 0)  // 3D charts start without a legend
CT SAVE DOCUMENT($area; $folder.file("3d-column.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

![A 3D column chart](images/charts/3d-column.png)

- `CT SET 3D VIEW(area; chart; rotation; elevation)`: both from 0 to 90 degrees (error 66
  outside; 30 and 20 by default). The editor's View panel does the same.
- The back wall, side wall and floor are part 1 with specifics 1, 2 and 3; only their fill can
  be set.
- 3D charts draw grid lines on the walls at the major ticks of the values axis, and no value
  labels. `CT SET DEPTH` adds depth to 2D column, picture, area and pie charts (pie: vertical
  depth only); it does not apply to 3D charts
  (error 55).

## Limits

- 1 to 4096 categories and 1 to 1024 series per chart (errors 27 to 30 outside).
- 32000 objects per document; documents up to 3500 × 3500 points.
- `CT Chart arrays` takes every value as given: arrays have no "missing value". Charts made from
  records leave a value missing when no record falls in its category and series; columns,
  points and pie slices are then left out, lines break, and areas drop to 0.
