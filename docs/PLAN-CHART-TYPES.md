# Plan: more chart types and options, without new commands

Goal: new chart types and chart options, reachable from 4D code and from the editor, using only
the 115 legacy commands. Each addition takes a code value the legacy API leaves unused. Legacy
code values and their behaviour stay unchanged.

Sources:
- the 4D Chart 2004 Language Reference, "Parameter Codes" and "Command Codes" (pp. 230–237);
- the identical v11 pages:
  [Parameter Codes](https://4d.developpez.com/documentation/4DDocV11/CMU/CMU14712.HTM) and
  [Command Codes](https://4d.developpez.com/documentation/4DDocV11/CMU/CMU14711.HTM);
- the 4D 2003 User Reference, chapter 10;
- the current code, as of `main` at `98afbaa`.

## Status

- **Phase 1: done.**
  - Done: the extension block (kept, validated, returned by GET only when set, kept across type
    changes), the palette (element 32), and [chart-extensions.md](chart-extensions.md).
  - Done with phases 4 and 5: menu codes 12009–12014 and their strings in all five languages,
    validation of the new type codes (31 unknown, 52 type option out of range, 29/30 data that
    doesn't fit).

- **Phase 2: done.** Options 21 and 23–29, parts 10 and 13, and gradient patterns 100–103.
  Leader lines (part 13) share one style per chart rather than one per category.

- **Phase 3: done.** Option 22, axis code 3 across the axis, label, title and grid commands,
  options 30 (series on the second axis) and 31 (combination column and line charts).

- **Phase 4: done.** Bubble (9), waterfall (10, connector part 11) and stock (11), menu codes
  12009–12011. Too many series for a waterfall or stock chart is error 30 (too many series)
  rather than 29. Stock style 0 with 2 or 3 series draws as bars (a candlestick needs an open).
  `CT Get legend text` and `CT SET LEGEND TEXT` follow each type's legend items.

- **Phase 5: done.** Histogram (12), box plot (13, part 12, one style per series) and heat map
  (14), menu codes 12012–12014. Box plot quartiles use linear interpolation (`QUARTILE.INC`);
  defaults are 1.5 × IQR whiskers with outliers shown. The heat map's legend is a five-step
  colour scale, and its diverging scale takes series 2's colour for negative values.

- **Phase 6: done.** The Options panel (4010) shows the new types' options and the extension
  block (option 28 for waterfall and histogram too). Chart > 2D and the New chart panel list the
  new types; the toolbar's chart buttons keep the legacy set. A click selects parts 11 and 12, so
  `CT GET CHART PART` returns them. Tips name the meaning of the colours for waterfall and stock
  charts, and the pair for bubbles. ChartKit: `cs.Chart.Type` codes and the types' options by
  name in `cs.Chart.Chart.options()`.

- **3D enhancements: accepted** (see [below](#3d-enhancements-accepted)).
  - Phase A: done. Depth order by column, rotation 0–360 with walls and labels following it,
    lighting (option 33).
  - Phase B: done. Drag to rotate (Option/Alt-drag), surface charts (options 36-38),
    perspective (34), column shapes (35), value labels and tips on 3D charts, seamless faces
    and floor shadows (39).

## What the legacy API already has

Not new, and must keep working:
- stacked and 100% ("stacked proportional") area, column, line, scatter and picture charts
  (option 2);
- horizontal orientation (option 1);
- column overlap and gap (options 3, 4);
- pie start angle (option 1) and pulled-out slices (`CT EXPLODE PIE`);
- XY point forms, line types and a regression line (XY options 1–3);
- 2D depth (`CT SET DEPTH`), and 3D view and depth.

Legacy feature with **no** language access: the **logarithmic Values axis**. It is a check box in
the User Reference's Values axis dialog. Neither `CT SET REAL SCALE` nor any option code covers it
(checked in the 2004 and v11 references), so it needs an extension code like the new features.

## Extension points

| Extension point | Legacy range | Extension range |
|---|---|---|
| Chart type (`CT Chart arrays/selection/data`, `CT SET CHART TYPE`, `CT Get chart type`) | 1–8 (2D), 100–105 (3D) | 9 and up (2D) |
| `CT SET/GET CHART OPTIONS` array | elements 1–8 at most, per type | **elements 21 and up, the same meaning for every type** |
| `partType` (chart fill/line/text attributes, `CT GET CHART PART`) | 1–9 | 10 and up |
| `partSpecifics` for axes, labels, titles, grid lines | 0 category, 1 series, 2 values | 3 = second values axis |
| `axis` (`CT SET AXIS/LABEL/TITLE ATTRIBUTES`, `CT SHOW GRID LINES`) | 0–2 | 3 = second values axis |
| `pattern` (fill attributes) | 1–36 | 100 and up: gradients |
| Menu commands (`CT DO COMMAND`, `CT MENU STATUS`) | 12001–12008, 13001–13006 | 12009 and up |

Rules:
- **No extension, no change.** Without extension elements, options and codes, a chart lays out
  and saves exactly as today. Charts saved with an extension code load in this version only. The
  document format version doesn't change, because older versions reject unknown type codes with
  error 31 anyway.
- **Errors use the existing codes:** an unknown type is 31 (invalid chart type), a value out of
  range 52, and data that doesn't fit a type's convention 27/29 (too few categories or series).
- **One extension block for every type.** Option elements 21 and up mean the same thing whatever
  the chart type, so code can set them without knowing the type's legacy table. Elements a type
  can't use are stored and ignored.
- **Documented as extensions.** Every code goes into a new `docs/chart-extensions.md` and into
  the notes in `docs/compatibility.md` (via `tools/gen_plugin_tables.py`), as area property 100
  is.

### Prerequisite fix

`ChartSpec::setOptions` keeps only as many elements as the type's legacy table has, so element 21
would be dropped today. It must keep up to 40 elements and pad with defaults. `CT GET CHART
OPTIONS` must return the extension block only when some element in it is set, so that legacy
code receiving the array sees the legacy length.

## Option elements 21 and up

| Element | Meaning | Values | Applies to |
|---|---|---|---|
| 21 | Values axis scale | 0 linear, 1 logarithmic (base 10). Values ≤ 0 are not plotted. | area, column, line, scatter, picture, XY (Y axis) |
| 22 | Second values axis scale | as 21 | charts with series on the second axis |
| 23 | Line shape | 0 straight, 1 smooth (monotone cubic, no overshoot), 2 step | line, area, XY lines |
| 24 | Point markers | 0 as legacy (line option 3), 1 none, 2 circle, 3 square, 4 diamond, 5 triangle | line, scatter, area |
| 25 | Trend line per series | 0 none, 1 linear regression, 2 moving average | area, column, line, scatter |
| 26 | Moving average period | 2–100 (default 3) | with 25 = 2 |
| 27 | Pie hole (donut) | 0–90 percent of the radius | pie |
| 28 | Column corner radius | 0–20 points | column, waterfall, histogram |
| 29 | Pie label leader lines | 0 off, 1 on (labels outside the pie, joined by a line) | pie |
| 30 | Series on the second values axis | bit mask: bit *n* − 1 set = series *n* (series 1–31) | area, column, line, scatter |
| 31 | Series drawn as lines (combination chart) | bit mask, as 30 | column |
| 32 | Default colour palette | 0 current, 1 classic Mac palette, 2 colour-blind safe (Okabe–Ito), 3 greys, 4 pastel | all; applies to series without explicit colours |

Notes:
- **Second values axis (30) with axis code 3.** `CT SET AXIS/LABEL/TITLE ATTRIBUTES` and
  `CT SHOW GRID LINES` style it. It is drawn on the right of the plot, or on top for horizontal
  charts. `CT SET REAL SCALE` has no axis parameter, so the second axis is always scaled
  automatically. That is a limitation to document; changing it would need a command.
- **Combination chart (31).** Per-series chart kinds were the one idea that seemed to need a
  command. A bit mask on the column type covers the common case: columns with some series as
  lines. Columns with areas, or more than 31 series, stay out of scope.
- **Gradients through pattern codes**, so they are set per part with the existing fill command:
  100 vertical (lighter at the top), 101 horizontal, 102 radial, 103 vertical (darker at the top).

New part types (`partType`):

| Code | Part | `partSpecifics` |
|---|---|---|
| 10 | Trend line | series × 100 |
| 11 | Waterfall connector lines | 0 |
| 12 | Box plot median and whiskers | series × 100 |
| 13 | Pie leader lines | category × 100 |

## New chart types (2D)

Each type reads the existing category × series × values table through a stated convention.

| Code | Type | Data convention | Type options (elements 1–8) | Menu |
|---|---|---|---|---|
| 9 | Bubble | XY: categories are X values. Series pairs: series 2k−1 = Y, series 2k = bubble size (area-proportional). Odd number of series: error 29. | 1 max bubble diameter, % of plot (default 15); 2 negative sizes: 0 hide, 1 show hollow | 12009 |
| 10 | Waterfall | One series of changes; categories are steps. | 1 orientation; 2 total bar at the end: 0/1; 3 gap % (as column 4). Colours: series parts 100 increase, 200 decrease, 300 total | 12010 |
| 11 | Stock | 2 series (high, low), 3 (high, low, close) or 4 (open, high, low, close), by count. | 1 style: 0 candlestick (needs 4), 1 open-high-low-close bars, 2 high-low lines. Colours: series 100 up, 200 down | 12011 |
| 12 | Histogram | Each series's values are observations; category names are ignored. | 1 bin count (0 = automatic, Sturges); 2 cumulative: 0/1; 3 bins as: 0 counts, 1 percent | 12012 |
| 13 | Box plot | One box per series; its values across the categories are the samples. | 1 whiskers: 0 min–max, 1 1.5 × IQR; 2 show outliers: 0/1; 3 show mean marker: 0/1 | 12013 |
| 14 | Heat map | Categories × series grid, coloured by value. | 1 colour scale: 0 sequential (palette from fill colour), 1 diverging around 0; 2 show values in cells: 0/1 | 12014 |

Out of scope, because they don't fit the category × series table or the commands:
- **Hierarchical charts** (treemap, sunburst): no hierarchy in the data commands.
- **Flow and network charts** (Sankey and similar): no source/target structure.
- **Gauges and maps.**
- **New 3D types:** the existing six cover the legacy set, and 3D additions have the poorest
  cost/benefit.

## Phases

Each phase is one PR with native layout tests, rendered images checked by eye, tool4d tests
through the legacy commands, the extension codes in `docs/chart-extensions.md` and the generator
notes, and editor menu entries.

1. **Infrastructure.**
   - Keep extension option elements (40 elements; GET returns the legacy length unless the block
     is set).
   - Validation for new type codes, with errors 31 and 52.
   - `docs/chart-extensions.md`.
   - Menu codes 12009 and up, and their strings in all five languages.
   - The palette (32).
2. **Options on existing types.**
   - Logarithmic scale (21): legacy parity. It also gets its check box in the UI parity Axis
     panel.
   - Line shapes (23) and markers (24).
   - Trend lines and moving average (25, 26, part 10).
   - Donut (27) and leader lines (29, part 13).
   - Column corner radius (28).
   - Gradient pattern codes.
3. **Second axis and combination charts.** Elements 22, 30 and 31, and axis code 3 across the
   axis, label, title and grid commands.
4. **New types A:** bubble (9), waterfall (10, part 11) and stock (11).
5. **New types B:** histogram (12), box plot (13, part 12) and heat map (14).
6. **Editor.** The Options panel from UI parity phase 3 shows each type's legacy options plus the
   extension block. The chart gallery includes the new types. Hit-testing and `CT GET CHART PART`
   cover the new parts.

Phases 2–5 each depend only on phase 1, and they touch mostly separate layout functions. Phase 6
follows UI parity phase 3.

### 3D enhancements (accepted)

Proposed after phase 3 and accepted; done in two PRs, phase A (items 1–3) and phase B (the rest).

Before this work, the 3D types (100–105) used an orthographic projection with rotation and elevation clamped to
0–90°, fixed side and top shades, and one painter's sort of all faces by their average depth.

1. **Correct depth order.** Sorting single faces by average depth draws some faces of neighbouring
   columns in the wrong order at certain angles. Sort whole columns (back to front by series and
   category, following the rotation), then each column's faces.
2. **Full rotation.** Accept 0–360° (an extension of the legacy 0–90 range); place the walls on
   the far sides and the axis labels on the near ones for the current angle.
3. **Lighting.** Shade each face from its normal and a fixed light (Lambert), instead of fixed
   factors, so sides darken and lighten as the chart turns. Keep the legacy look as the default.
4. **Perspective.** An optional perspective projection with a mild field of view.
5. **Surface charts.** Colour by value with the palette (32) or a colour scale, contour lines,
   a floor projection, smoother surfaces by subdivision, and a colour-scale legend.
6. **Column shapes.** Cylinder, cone and pyramid in addition to boxes.
7. **Interactive rotation.** Drag (with a modifier) in the area to rotate and tilt, with a live
   preview; the 3D View panel (UI parity phase 3) gets the same controls as numbers.
8. **Details.** Value labels and tips on 3D columns; hairline seams between adjacent faces
   removed; optional floor shadow and wall transparency.

New settings go in the extension block, like phases 2–3: none needs a new command.

| Element | Meaning | Values | Phase |
|---|---|---|---|
| 33 | Lighting | 0 fixed shades (legacy), 1 Lambert shading from a light fixed to the view | A |
| 34 | Projection | 0 orthographic (legacy), 1 perspective | B |
| 35 | Column shape (3D column) | 0 box, 1 cylinder, 2 cone, 3 pyramid | B |
| 36 | Surface colours | 0 legacy shades of series 1, 1 by value in bands of the palette | B |
| 37 | Surface smoothing | 0 none, 1–3 subdivision levels | B |
| 38 | Surface extras (bit mask) | 1 contour lines, 2 floor projection, 4 colour-scale legend | B |
| 39 | Floor shadow | 0 none, 1 shadow under columns | B |

Rotation 0–360 is accepted by `CT SET 3D VIEW` itself (error 66 above 360, as before above 90).
Interactive rotation (7) needs no element: it changes the 3D view, one undo step per drag.
Value labels, tips and seamless faces (8) need none either; wall transparency stays out.

Order: 1, 2 and 3 (correctness and the look most charts get), then 7, then 5, then 4 and 6.

## Tests

- **Layout:** for each option and type, geometry checks on the scene, as `axis_label_attributes`
  does. Examples:
  - log axis ticks at powers of ten;
  - a smooth line passing through every data point without overshoot;
  - waterfall bars starting where the previous one ended;
  - box quartiles on a known sample;
  - histogram bin counts.
- **Rendering:** PNG exports of every type and option, looked at, and kept as small golden images
  where stable.
- **tool4d:** `CT SET CHART OPTIONS` with extension elements, `CT GET CHART OPTIONS` length rules,
  `CT Chart arrays` with each new type, and errors 27/29/31/52 for bad data or values.
- **Compatibility:** every legacy example in the Language Reference still lays out unchanged.
  This is covered by the existing tests, plus a check that a chart without extensions serializes
  byte for byte as before.

## Risks

- **Conventions are invisible in code.** `CT Chart arrays(area; 9; …)` doesn't say "pairs of
  series". This is mitigated by clear errors and by `docs/chart-extensions.md` with an example per
  type.
- **Bit masks** limit combination and second-axis charts to 31 series.
- **Code from other tools.** Code that switches on `CT Get chart type` meets new values. Legacy
  code only sees them on charts that use extensions.
- **Interaction with the UI parity work.** The Options and Axis panels must know the extension
  elements. Phase 6 waits for UI phase 3, and the log scale check box is shared.
