# 4D Chart extensions

This plugin adds features through code values the legacy commands leave unused; there are no new
commands. Legacy values keep their documented meaning, and a document that uses no extension
behaves exactly as before. The plan is in [PLAN-CHART-TYPES.md](PLAN-CHART-TYPES.md).

## Area properties (`CT SET AREA PROPERTY`, `CT GET AREA PROPERTY`)

| Property | Values | Meaning |
|---|---|---|
| 100 | 0 follow 4D (default), 1 English, 2 Japanese, 3 French, 4 German, 5 Spanish | Interface language of the area: menus, tools, dialogs, `CT MENU STATUS` names. Area -1 sets it for the areas created afterwards. |

Properties 0 and 1 are legacy (where templates are saved and loaded in client/server).

## Chart options (`CT SET CHART OPTIONS`, `CT GET CHART OPTIONS`)

Elements 1 to 8 keep their legacy meaning for each chart type (Language Reference, "Parameter
Codes"). Elements **21–40** form the extension block, with the same meaning for every chart
type. Elements 9–20 are unused.

- To use the block, pass an array of 21 to 40 elements. Unset elements are 0, which means the
  legacy behaviour.
- An array of legacy length leaves the block as it was.
- `CT GET CHART OPTIONS` returns the legacy length unless an element of the block is set; then
  it returns 40 elements.
- `CT SET CHART TYPE` keeps the block and resets the legacy elements to the new type's defaults.
- A value out of range sets error 52 (invalid attribute) and changes nothing.
- Elements 1–8 are set from the array too, so get the options first (`CT GET CHART OPTIONS`) and
  change only what you need: an array of zeros also sets, for example, a column chart's gap to 0.

| Element | Meaning | Values | Applies to |
|---|---|---|---|
| 21 | Logarithmic values axis (the legacy dialog's "Logarithmic" check box, which no command could set) | 0 linear, 1 base 10. Ticks at powers of ten. Values ≤ 0 are not drawn; bars and areas start at the axis minimum. Manual scale limits (`CT SET REAL SCALE`) apply when positive. | area, column, line, scatter, picture, XY (Y axis) |
| 22 | Second values axis scale | 0 linear, 1 logarithmic (as 21) | charts with series on the second axis |
| 23 | Line shape | 0 straight, 1 smooth (monotone cubic: through every point, no overshoot), 2 step (changes halfway between points) | line, area (edges), XY straight lines |
| 24 | Point markers | 0 as legacy (scatter always, line per its option 3, squares), 1 none, 2 circle, 3 square, 4 diamond, 5 triangle | line, scatter; area (2–5 only) |
| 25 | Trend line per series | 0 none, 1 linear regression (in the axis' space, so straight on a log axis), 2 moving average. Drawn as part 10. | area, column, line, scatter |
| 26 | Moving average period | 0 the default (3), or 2–100 categories | with 25 = 2 |
| 27 | Pie hole (donut) | 0–90, percent of the radius | pie |
| 28 | Column corner radius | 0–20 points | column, waterfall, histogram |
| 29 | Pie label leader lines | 0 off, 1 on (for labels outside the pie). Drawn as part 13. | pie |
| 30 | Series on the second values axis | Bit mask: bit *n* − 1 set puts series *n* (1–31) on axis 3, scaled on its own and drawn on the far side (right, or top for a horizontal chart). These series are never stacked. | area, column, line, scatter |
| 31 | Series drawn as lines (combination chart) | Bit mask, as 30: those series of a column chart are drawn as lines over the bars (markers per 24; none when 24 = 1) and take no bar position. Never stacked. | column |
| 32 | Default series colours | 0 the plugin's default, 1 the classic Macintosh 16-colour palette, 2 colour-blind safe (Okabe & Ito), 3 greys, 4 pastel. Series still in the previous palette's colours change; colours set with `CT SET CHART FILL/LINE ATTRIBUTES` stay. | all |
| 33 | 3D lighting | 0 fixed shades (legacy: sides darker, tops lighter), 1 each face shaded by its angle to a light above and to the left of the viewer, so faces lighten and darken as the chart turns | 3D types (100–105) |
| 34 | 3D projection | 0 orthographic (legacy), 1 perspective (a mild one: the eye 2.5 box diagonals away). Axis labels are drawn over the chart. | 3D types |
| 35 | 3D column shape | 0 box (legacy), 1 cylinder, 2 cone, 3 pyramid, in the column's footprint. Cones and pyramids point from the zero line to the value. Curved and slanted sides are always shaded by their angle to the light. | 3D column |
| 36 | 3D surface colours | 0 shades of series 1 by height (legacy), 1 bands of the palette (element 32) between the values axis' major ticks | 3D surface |
| 37 | 3D surface smoothing | 0 none (legacy), 1–3: each cell divided 2, 4 or 8 times along each side, on a smooth (Catmull-Rom) surface through every data point | 3D surface |
| 38 | 3D surface extras | Bit mask: 1 contour lines at the major ticks, 2 a map on the floor (the bands when 36 = 1, and the contour lines), 4 a colour scale beside the chart (with 36 = 1) | 3D surface |
| 39 | 3D floor shadow | 0 none, 1 a soft shadow under each column, clipped to the floor | 3D column, triangle, spike |

Example:

```4d
ARRAY INTEGER($options; 32)
$options{1}:=0  // Column: vertical (legacy element 1)
$options{32}:=2  // colour-blind safe palette
CT SET CHART OPTIONS($area; $chart; $options)
```

## Chart types (`CT Chart arrays/selection/data`, `CT SET CHART TYPE`, `CT Get chart type`)

Codes 9 and up are 2D types that read the usual category × series × values table through a
convention. Data that doesn't fit the convention is refused with error 29 (too few series) or 30
(too many), by the chart creation commands, by `CT SET CHART TYPE` (the chart stays as it was) and
by `CT UPDATE CHART`. Other codes are still error 31. Their type options (elements 1–8) are checked:
a value out of range is error 52.

| Code | Type | Data | Type options (defaults) | Colours |
|---|---|---|---|---|
| 9 | Bubble | XY: categories are the X values (numbers or dates; text categories are 1, 2, 3…). Series come in pairs: series 2*k* − 1 is Y, series 2*k* the bubble size. An odd number of series is error 29. | 1 largest bubble diameter, 1–100 % of the plot's smaller side (15); 2 negative sizes: 0 hidden, 1 hollow (0) | pair *k* takes series *k*'s style (`partSpecifics` *k* × 100) |
| 10 | Waterfall | One series of changes, categories are the steps. More series: error 30. Missing values draw no bar. | 1 orientation: 0 vertical, 1 horizontal (0); 2 total bar at the end: 0/1 (1); 3 gap, 0–100 % of the bar width (30) | series 1 increases, 2 decreases, 3 the total; part 11 the connector lines |
| 11 | Stock | By series count: 2 high, low; 3 high, low, close; 4 open, high, low, close. Fewer than 2: error 29; more than 4: error 30. | 1 style: 0 candlestick, 1 open-high-low-close bars, 2 high-low lines (0). A candlestick needs an open: with 2 or 3 series style 0 draws as 1. | series 1 up, 2 down: close ≥ open, or without an open close ≥ the previous close |
| 12 | Histogram | Each series' values are observations; category names are ignored. Every series is counted in the same bins, from the smallest observation to the largest. | 1 bin count, 0 automatic (Sturges: ⌈log₂ *n*⌉ + 1 for the largest series' *n*) or 1–200 (0); 2 cumulative: 0/1 (0); 3 bars as: 0 counts, 1 percent of the series' observations (0) | each series its own colour; series side by side within a bin |
| 13 | Box plot | One box per series; its values across the categories are the samples. | 1 whiskers: 0 minimum to maximum, 1 the farthest values within 1.5 × IQR of the box (1); 2 mark the values beyond the whiskers: 0/1 (1); 3 mark the mean (a diamond): 0/1 (0) | box: the series' fill; median, whiskers and mean: part 12 |
| 14 | Heat map | A grid of categories (columns) by series (rows, the first at the top), each cell coloured by its value. Missing values leave the cell empty. | 1 colour scale: 0 sequential, 1 diverging around 0 (0); 2 values in the cells: 0/1 (0) | sequential: a pale tint of series 1's fill colour at the smallest value to the colour at the largest; diverging: white at 0, series 1's colour at the largest \|value\| above 0, series 2's below |

- **Bubble sizes** are area-proportional: the diameter is the largest diameter × √(|size| ÷ the
  largest |size|). A size of 0 draws nothing. Larger bubbles are drawn first, slightly
  transparent. With automatic scales both axes leave room for the largest bubble. The legend
  has one item per pair, named by its Y series.
- **Waterfall** bars start where the previous one ended, from 0; the total bar goes from 0 to the
  sum. Its category label, and the legend items (Increase, Decrease, Total), are in the
  area's interface language (area property 100). Option 28 rounds the corners.
- **Stock** charts have no values axis zero: the axis covers the lows and highs. The legend items
  are Up and Down, in the area's interface language too.
- **Histogram** bins are equal, the largest observation in the last one; the X axis shows the
  observations' scale, the values axis the counts (or percent). Value labels give each bar's
  count.
- **Box plot** quartiles interpolate linearly between the sorted samples (as Excel's
  `QUARTILE.INC`). The values axis covers the whiskers, and the outliers when they are shown.
  Value labels give the median.
- **Heat map** rows are labelled with the series axis' label attributes (axis 1; on the left, or
  the right with label position 4) and columns with the category axis'. The legend shows five
  steps of the colour scale; `CT Get legend text` returns their values.
- The extension block applies as listed above; elements that a type can't use are kept and
  ignored.

Example: a waterfall with a different colour for decreases.

```4d
ARRAY TEXT($steps; 4)
ARRAY TEXT($series; 1)
ARRAY REAL($changes; 4)
// ... $steps{1}:="Start", $changes{1}:=120, $changes{2}:=-30 ...
$chart:=CT Chart arrays($area; 10; 1; $steps; $series; $changes)
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 200; 2; CT Index to color(3))  // decreases
CT SET CHART LINE ATTRIBUTES($area; $chart; 11; 0; 2; CT Index to color(16); 1)  // connectors
```

## Menu commands (`CT DO COMMAND`, `CT MENU STATUS`)

| Command | Item |
|---|---|
| 12009 | Chart type: 2D Bubble |
| 12010 | Chart type: 2D Waterfall |
| 12011 | Chart type: 2D Stock |
| 12012 | Chart type: 2D Histogram |
| 12013 | Chart type: 2D Box Plot |
| 12014 | Chart type: 2D Heat Map |

They work as 12001–12008: they change the selected chart's type, are checked for its current
type, and are unavailable when the chart's data doesn't fit the type.

In the editor they are in Chart > 2D, after the legacy types, and in the New chart panel's type
list. The Options panel (4010) shows each type's own options above the extension block, and a
click selects parts 11 and 12 (`CT GET CHART PART`). The ChartKit component names them in
`cs.Chart.Type` (`bubble`, `waterfall`, `stock`, `histogram`, `boxPlot`, `heatMap`) and takes their
options by name in `.options()`.

## 3D view (`CT SET 3D VIEW`)

Rotation accepts 0–360 degrees, an extension of the legacy 0–90; elevation stays 0–90. Values
outside these ranges set error 66, as before. As the chart turns, the back
and side walls move to the far sides, the value labels go up the open edge of the side wall, and
the category and series labels go along the near edges of the floor. 360 shows the same view
as 0. Columns, ribbons and surface cells are drawn back to front for the current angle, so
neighbouring columns never cover each other wrongly.

In an enterable area, Option-drag (Alt-drag on Windows) on a 3D chart turns it (left and right)
and tilts it (up and down), half a degree per point, with the chart redrawn as the mouse moves.
The values are whole degrees in the same ranges as the 3D View dialog (rotation 0–359, elevation
0–90), and one drag is one undo step. A plain drag still moves the chart.

3D charts also draw value labels (`CT SET VALUES`) by their columns, cones, spikes and line
points (not on surfaces), hidden by the columns in front of them, and tips name the category and
value under the mouse (`CT SET TIPS` contents: value, percentage of the category, or both).

## Axis 3: the second values axis

`axis` 3 (and `partSpecifics` 3 for axis, label, title and grid line parts) addresses the second
values axis in `CT SET/GET AXIS ATTRIBUTES`, `CT SET/GET LABEL ATTRIBUTES`,
`CT SET/GET TITLE ATTRIBUTES`, `CT SHOW GRID LINES` and the chart attribute commands. Its labels
default to the far side (label position 4). `CT SET REAL SCALE` has no axis parameter, so the second
axis is always scaled automatically. Axis numbers above 3 still give error 47.

## Chart parts (`partType` of the chart attribute commands, `CT GET CHART PART`)

| Part | What | `partSpecifics` | Attributes |
|---|---|---|---|
| 10 | Trend line (option 25) | series × 100 | line (default: the series colour, dashed, 1.5 pt) |
| 11 | Waterfall connector lines | 0 (one style per chart) | line (default: grey, 0.75 pt) |
| 12 | Box plot median, whiskers and mean marker | series × 100 | line (default: black, 1 pt; the median is drawn 1.5 times as wide) |
| 13 | Pie leader lines (option 29) | category × 100 for `CT GET CHART PART`; any value for the attribute commands (one style per chart) | line (default: grey, 0.75 pt) |

## Fill patterns (`pattern` of the fill attribute commands)

| Code | Fill |
|---|---|
| 100 | Gradient, vertical: a lighter tint of the colour at the top, the colour at the bottom |
| 101 | Gradient, horizontal: lighter at the left |
| 102 | Gradient, radial: lighter at the centre |
| 103 | Gradient, vertical: the colour at the top, lighter at the bottom |

Line patterns stay 1–36.
