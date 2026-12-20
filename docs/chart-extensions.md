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
| 28 | Column corner radius | 0–20 points | column |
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
| 13 | Pie leader lines (option 29) | category × 100 for `CT GET CHART PART`; any value for the attribute commands (one style per chart) | line (default: grey, 0.75 pt) |

## Fill patterns (`pattern` of the fill attribute commands)

| Code | Fill |
|---|---|
| 100 | Gradient, vertical: a lighter tint of the colour at the top, the colour at the bottom |
| 101 | Gradient, horizontal: lighter at the left |
| 102 | Gradient, radial: lighter at the centre |
| 103 | Gradient, vertical: the colour at the top, lighter at the bottom |

Line patterns stay 1–36.
