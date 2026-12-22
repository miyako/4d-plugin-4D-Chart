# Charts

Commands that create charts and set their type, options, axes, scales, labels, titles, legends, value labels, colours and 3D view.

<!-- BEGIN reference -->
| Command | Summary |
|---|---|
| [CT Chart arrays](#ct-chart-arrays) | Creates a chart in an area from three arrays: category labels, series labels and the data values. Returns the new chart's object ID. |
| [CT Chart selection](#ct-chart-selection) | Creates a chart from the current selection of a table: one category per record (or per distinct value), one series per values field. Returns the new chart's object ID. |
| [CT Chart data](#ct-chart-data) | Creates a chart from the current selection of a table, taking the category, the series and the value of each record from three fields. Returns the new chart's object ID. |
| [CT GET CHART FILL ATTRIBUTES](#ct-get-chart-fill-attributes) | Returns the fill pattern and colour of a chart part. |
| [CT SET CHART FILL ATTRIBUTES](#ct-set-chart-fill-attributes) | Sets the fill pattern and colour of a chart part. |
| [CT GET CHART TEXT ATTRIBUTES](#ct-get-chart-text-attributes) | Returns the font, size, style and colour of the text of a chart part. |
| [CT SET CHART TEXT ATTRIBUTES](#ct-set-chart-text-attributes) | Sets the font, size, style and colour of the text of a chart part. |
| [CT GET CHART LINE ATTRIBUTES](#ct-get-chart-line-attributes) | Returns the line pattern, colour and width of a chart part. |
| [CT SET CHART LINE ATTRIBUTES](#ct-set-chart-line-attributes) | Sets the line pattern, colour and width of a chart part. |
| [CT GET VALUE ATTRIBUTES](#ct-get-value-attributes) | Returns how data values are labelled on a chart. |
| [CT SET VALUE ATTRIBUTES](#ct-set-value-attributes) | Sets how data values are labelled on a chart: where the labels go, what they show, their orientation and format. |
| [CT SHOW GRID LINES](#ct-show-grid-lines) | Shows or hides the major or minor grid lines of one axis of a chart. |
| [CT GET AXIS ATTRIBUTES](#ct-get-axis-attributes) | Returns the tick marks, crossing location and direction of one axis of a chart. |
| [CT SET AXIS ATTRIBUTES](#ct-set-axis-attributes) | Sets the tick marks, crossing location and direction of one axis of a chart. |
| [CT GET LABEL ATTRIBUTES](#ct-get-label-attributes) | Returns the position, orientation, format and frequency of the labels of one axis of a chart. |
| [CT SET LABEL ATTRIBUTES](#ct-set-label-attributes) | Sets the position, orientation, format and frequency of the labels of one axis of a chart. |
| [CT GET TITLE ATTRIBUTES](#ct-get-title-attributes) | Returns the position, orientation and text of the title of one axis of a chart. |
| [CT SET TITLE ATTRIBUTES](#ct-set-title-attributes) | Sets the position, orientation and text of the title of one axis of a chart. |
| [CT GET LEGEND ATTRIBUTES](#ct-get-legend-attributes) | Returns the display settings of a chart's legend. |
| [CT SET LEGEND ATTRIBUTES](#ct-set-legend-attributes) | Sets whether and where a chart's legend is shown, its layout and item order. |
| [CT Get legend text](#ct-get-legend-text) | Returns the text of one legend item: the custom text if one was set, otherwise the series label (category label for a pie chart). |
| [CT SET LEGEND TEXT](#ct-set-legend-text) | Replaces the text shown for one legend item without changing the chart data. |
| [CT GET REAL SCALE](#ct-get-real-scale) | Returns the numeric scale settings of the values axis of a chart. |
| [CT SET REAL SCALE](#ct-set-real-scale) | Sets the numeric scale (limits and tick increments) of the values axis of a chart. |
| [CT GET X REAL SCALE](#ct-get-x-real-scale) | Returns the numeric scale settings of the X axis (category axis) of an XY chart. |
| [CT SET X REAL SCALE](#ct-set-x-real-scale) | Sets the numeric scale (limits and tick increments) of the X axis (category axis) of an XY chart. |
| [CT GET DATE SCALE](#ct-get-date-scale) | Returns the date scale (limits and tick increments) of the values axis of a chart. |
| [CT SET DATE SCALE](#ct-set-date-scale) | Sets the date scale (limits and tick increments) of the values axis of a chart. |
| [CT GET X DATE SCALE](#ct-get-x-date-scale) | Returns the date scale (limits and tick increments) of the X axis of an XY chart. |
| [CT SET X DATE SCALE](#ct-set-x-date-scale) | Sets the date scale (limits and tick increments) of the X axis of an XY chart. |
| [CT GET DEPTH](#ct-get-depth) | Returns the depth effect (pseudo-3D offset) of a 2D chart. |
| [CT SET DEPTH](#ct-set-depth) | Gives a 2D chart a depth effect: bars and areas get side and top faces offset by the given amounts. |
| [CT GET 3D VIEW](#ct-get-3d-view) | Returns the viewing angles of a 3D chart. |
| [CT SET 3D VIEW](#ct-set-3d-view) | Sets the rotation and elevation from which a 3D chart is viewed. |
| [CT GET CHART PART](#ct-get-chart-part) | Returns the chart part the user last clicked (or double-clicked) in the chart. |
| [CT GET CHART OPTIONS](#ct-get-chart-options) | Fills an array with the type-specific options of a chart. |
| [CT SET CHART OPTIONS](#ct-set-chart-options) | Sets the type-specific options of a chart from an array, including the plugin's extension options (elements 21-40). |
| [CT Get chart type](#ct-get-chart-type) | Returns the type code of a chart. |
| [CT SET CHART TYPE](#ct-set-chart-type) | Changes the type of an existing chart, keeping its data and styles. |
| [CT UPDATE CHART](#ct-update-chart) | Rebuilds a chart made by CT Chart selection or CT Chart data from the current selection of its table, using the same fields and grouping. |
| [CT Get chart picture](#ct-get-chart-picture) | Returns the picture assigned to a series of a chart or, if none, an image of the whole chart. |
| [CT SET CHART PICTURE](#ct-set-chart-picture) | Assigns a picture to a series of a chart; picture charts (type 3) draw their bars with it. |
| [CT EXPLODE PIE](#ct-explode-pie) | Pulls one slice, or all slices, of a pie chart away from the centre. |
| [CT GET TIPS ATTRIBUTES](#ct-get-tips-attributes) | Returns the tip (hover label) settings of a chart. |
| [CT SET TIPS ATTRIBUTES](#ct-set-tips-attributes) | Sets the tip (hover label) settings of a chart. |
| [CT GET CHART COORDINATES](#ct-get-chart-coordinates) | Returns the rectangle of a chart's plot area (the region inside the axes) in document coordinates. |
| [CT SET CHART COORDINATES](#ct-set-chart-coordinates) | Fixes the plot area of a chart to a given rectangle instead of letting the layout compute it. |

### CT Chart arrays

`CT Chart arrays (area; type; size; categoryArray; seriesArray; valuesArray) → Longint`

Creates a chart in an area from three arrays: category labels, series labels and the data values. Returns the new chart's object ID.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `type` | Integer | Chart type codes: 1 area, 2 column, 3 picture, 4 line, 5 scatter, 6 pie, 7 polar, 8 XY, 100 3D column, 101 3D line, 102 3D area, 103 3D surface, 104 3D triangle, 105 3D spike. |
| `size` | Integer | Initial frame: 1 or 2 give a frame from (10;10) to at most (578;390), kept inside the document; 3 a frame inset 10 points from every edge of the document. Other values: error 32. |
| `categoryArray` | Array | Categories: a Text, Real, Longint, Integer, Time, Date or Boolean array. Numeric and date categories keep their values (used on the X axis of XY charts). |
| `seriesArray` | Array | Series labels: an array of any of the same types; one series per element. |
| `valuesArray` | Array | Data values: a Real, Longint, Integer, Time or Date array, series-major: element (s-1) x categoryCount + c holds series s, category c. Extra elements are ignored. |

**Returns** (Longint): The chart's object ID, or -32000 on error.

- Series colours come from the default palette (see CT SET CHART OPTIONS element 32).
- 3D charts are created with the legend hidden.
- Charts made from arrays are not rebuilt by CT UPDATE CHART.

**Difference from the legacy plugin:** Extension: chart types 9 and up (docs/chart-extensions.md) read the data through a convention; data that doesn't fit sets error 29 or 30.

**Errors:** [1](errors.md#error-1) invalid area; [26](errors.md#error-26) too many objects in the document; [27](errors.md#error-27) no categories; [28](errors.md#error-28) more than 4096 categories; [29](errors.md#error-29) no series; [30](errors.md#error-30) more than 1024 series; [31](errors.md#error-31) invalid chart type; [32](errors.md#error-32) size not 1-3; [33](errors.md#error-33) category array of an unsupported type; [34](errors.md#error-34) values array is not numeric or date; [35](errors.md#error-35) series array of an unsupported type, or fewer values than categories x series.

**Thread-safe:** yes. **4D syntax:** `CT Chart arrays(&L;&L;&L;&Y;&Y;&Y):L`

**In the manual's samples:** [first chart](../01-getting-started.md#sample-first-chart), [form area](../01-getting-started.md#sample-form-area), [documents](../02-concepts.md#sample-documents), [3d](../04-chart-types.md#sample-3d), [axes](../04-chart-types.md#sample-axes), [chart part](../04-chart-types.md#sample-chart-part), [column options](../04-chart-types.md#sample-column-options), [gallery](../04-chart-types.md#sample-gallery), [pie](../04-chart-types.md#sample-pie), [xy](../04-chart-types.md#sample-xy), [orda arrays](../05-data.md#sample-orda-arrays), [export](../06-export-printing.md#sample-export), [preemptive job](../06-export-printing.md#sample-preemptive-job), [print](../06-export-printing.md#sample-print), [chartkit errors](../07-chartkit.md#sample-chartkit-errors)

### CT Chart selection

`CT Chart selection (area; type; size; groupCategory; table; categoryField; valuesFields) → Longint`

Creates a chart from the current selection of a table: one category per record (or per distinct value), one series per values field. Returns the new chart's object ID.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `type` | Integer | Chart type codes: 1 area, 2 column, 3 picture, 4 line, 5 scatter, 6 pie, 7 polar, 8 XY, 100 3D column, 101 3D line, 102 3D area, 103 3D surface, 104 3D triangle, 105 3D spike. |
| `size` | Integer | Initial frame, 1-3 (see CT Chart arrays). |
| `groupCategory` | Integer | 0: every record is its own category; non-zero: records with the same category value share one category and their values are summed. |
| `table` | Integer | Table number. |
| `categoryField` | Integer | Number of the field giving the category of each record. |
| `valuesFields` | Integer array | Integer, Longint or Real array of field numbers; each field becomes a series named after the field. |

**Returns** (Longint): The chart's object ID, or -32000 on error.

- Not thread-safe (reads records).
- The table's current record is restored afterwards.
- Categories from date or numeric fields keep their values; values from several records falling in the same cell are added together.
- The chart remembers its source, so CT UPDATE CHART can rebuild it from a new selection.

**Errors:** [1](errors.md#error-1) invalid area; [6](errors.md#error-6) invalid table number; [7](errors.md#error-7) invalid category or values field; [26](errors.md#error-26) too many objects in the document; [28](errors.md#error-28) more than 4096 categories; [29](errors.md#error-29) valuesFields is empty; [30](errors.md#error-30) more than 1024 series; [31](errors.md#error-31) invalid chart type (as CT Chart arrays); [32](errors.md#error-32) size not 1-3 (as CT Chart arrays); [35](errors.md#error-35) valuesFields is not a numeric array (checked before the area); [65](errors.md#error-65) the selection is empty.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT Chart selection(&L;&L;&L;&L;&L;&L;&Y):L`

**In the manual's samples:** [chart selection](../05-data.md#sample-chart-selection)

### CT Chart data

`CT Chart data (area; type; size; groupCategory; groupSeries; table; categoryField; seriesField; valuesField) → Longint`

Creates a chart from the current selection of a table, taking the category, the series and the value of each record from three fields. Returns the new chart's object ID.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `type` | Integer | Chart type codes: 1 area, 2 column, 3 picture, 4 line, 5 scatter, 6 pie, 7 polar, 8 XY, 100 3D column, 101 3D line, 102 3D area, 103 3D surface, 104 3D triangle, 105 3D spike. |
| `size` | Integer | Initial frame, 1-3 (see CT Chart arrays). |
| `groupCategory` | Integer | 0: every record is its own category; non-zero: records with the same category value share one category. |
| `groupSeries` | Integer | Accepted, but the implementation always combines records with the same series value into one series. |
| `table` | Integer | Table number. |
| `categoryField` | Integer | Field number of the category. |
| `seriesField` | Integer | Field number of the series. |
| `valuesField` | Integer | Field number of the value; values that fall in the same category/series cell are summed. |

**Returns** (Longint): The chart's object ID, or -32000 on error.

- Not thread-safe (reads records).
- The table's current record is restored afterwards.
- Categories from date or numeric fields keep their values; values from several records falling in the same cell are added together.
- The chart remembers its source, so CT UPDATE CHART can rebuild it from a new selection.
- Cells with no record are treated as missing values (not drawn).

**Errors:** [1](errors.md#error-1) invalid area; [6](errors.md#error-6) invalid table number; [7](errors.md#error-7) invalid category, series or values field; [26](errors.md#error-26) too many objects in the document; [28](errors.md#error-28) more than 4096 categories; [30](errors.md#error-30) more than 1024 series; [31](errors.md#error-31) invalid chart type (as CT Chart arrays); [32](errors.md#error-32) size not 1-3 (as CT Chart arrays); [65](errors.md#error-65) the selection is empty.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT Chart data(&L;&L;&L;&L;&L;&L;&L;&L;&L):L`

**In the manual's samples:** [chart data](../05-data.md#sample-chart-data)

### CT GET CHART FILL ATTRIBUTES

`CT GET CHART FILL ATTRIBUTES (area; object; partType; partSpecifics; pattern; color)`

Returns the fill pattern and colour of a chart part.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `partType` | Integer | Part type: 1 plot area, 2 legend, 3 axis, 4 axis labels, 5 axis title, 6 major grid lines, 7 minor grid lines, 8 series (pie: slice), 9 value labels; extensions 10 trend line, 13 pie leader lines. Parts with a fill: 1 (plot, or a 3D wall), 2, 8. |
| `partSpecifics` | Longint | Part specifics: for parts 3-7 the axis (0 category, 1 series, 2 values, 3 second values axis); for parts 8, 9 and 10 the series number x 100 (pie charts: category number x 100); for part 1 on a 3D chart, 1-3 selects one of the three walls; ignored for parts 2 and 13. |
| `pattern` | Integer (output) | Fill pattern: 1 none, 2 background, 3 solid, up to 36 legacy patterns; extensions 100 vertical gradient (lighter at top), 101 horizontal gradient (lighter at left), 102 radial gradient (lighter at centre), 103 vertical gradient (lighter at bottom). |
| `color` | Longint (output) | Fill colour (a 4D Chart colour value, see CT RGB to color / CT Index to color). |

- On error, output parameters receive -32000.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) parts 8-10 with a series number (partSpecifics / 100) out of range; [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) parts 3-5 with partSpecifics outside 0-3; [48](errors.md#error-48) parts 6-7 with partSpecifics outside 0-3; [52](errors.md#error-52) unknown part type, or the part has no attribute of this kind.

**Thread-safe:** yes. **4D syntax:** `CT GET CHART FILL ATTRIBUTES(&L;&L;&L;&L;&L;&L)`

**In the manual's samples:** [chart part](../04-chart-types.md#sample-chart-part)

### CT SET CHART FILL ATTRIBUTES

`CT SET CHART FILL ATTRIBUTES (area; object; partType; partSpecifics; pattern; color)`

Sets the fill pattern and colour of a chart part.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `partType` | Integer | Part type: 1 plot area, 2 legend, 3 axis, 4 axis labels, 5 axis title, 6 major grid lines, 7 minor grid lines, 8 series (pie: slice), 9 value labels; extensions 10 trend line, 13 pie leader lines. Parts with a fill: 1 (plot, or a 3D wall), 2, 8. |
| `partSpecifics` | Longint | Part specifics: for parts 3-7 the axis (0 category, 1 series, 2 values, 3 second values axis); for parts 8, 9 and 10 the series number x 100 (pie charts: category number x 100); for part 1 on a 3D chart, 1-3 selects one of the three walls; ignored for parts 2 and 13. |
| `pattern` | Integer | Fill pattern: 1 none, 2 background, 3 solid, up to 36 legacy patterns; extensions 100 vertical gradient (lighter at top), 101 horizontal gradient (lighter at left), 102 radial gradient (lighter at centre), 103 vertical gradient (lighter at bottom). -1: no change. |
| `color` | Longint | Fill colour; -1: no change. |

- For a pie chart, part 8 with category x 100 colours one slice.

**Difference from the legacy plugin:** Extension: pattern codes 100-103 are gradient fills (docs/chart-extensions.md).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) parts 8-10 with a series number (partSpecifics / 100) out of range; [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) parts 3-5 with partSpecifics outside 0-3; [48](errors.md#error-48) parts 6-7 with partSpecifics outside 0-3; [52](errors.md#error-52) unknown part type, or the part has no attribute of this kind.

**Thread-safe:** yes. **4D syntax:** `CT SET CHART FILL ATTRIBUTES(&L;&L;&L;&L;&L;&L)`

**In the manual's samples:** [3d](../04-chart-types.md#sample-3d), [axes](../04-chart-types.md#sample-axes), [chart part](../04-chart-types.md#sample-chart-part)

### CT GET CHART TEXT ATTRIBUTES

`CT GET CHART TEXT ATTRIBUTES (area; object; partType; partSpecifics; fontID; fontSize; style; color)`

Returns the font, size, style and colour of the text of a chart part.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `partType` | Integer | Part type: 1 plot area, 2 legend, 3 axis, 4 axis labels, 5 axis title, 6 major grid lines, 7 minor grid lines, 8 series (pie: slice), 9 value labels; extensions 10 trend line, 13 pie leader lines. Parts with text: 2 legend, 3 and 4 axis labels, 5 axis title, 8 and 9 value labels of the series. |
| `partSpecifics` | Longint | Part specifics: for parts 3-7 the axis (0 category, 1 series, 2 values, 3 second values axis); for parts 8, 9 and 10 the series number x 100 (pie charts: category number x 100); for part 1 on a 3D chart, 1-3 selects one of the three walls; ignored for parts 2 and 13. |
| `fontID` | Integer (output) | Font number (see CT Font number / CT Font name). |
| `fontSize` | Integer (output) | Size in points. |
| `style` | Integer (output) | Style bits: 0 plain, 1 bold, 2 italic, 4 underline, 8 outline, 16 shadow (summed). |
| `color` | Longint (output) | Text colour. |

- On error, output parameters receive -32000.
- Part 1 (plot) has no text: error 52.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) parts 8-10 with a series number (partSpecifics / 100) out of range; [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) parts 3-5 with partSpecifics outside 0-3; [48](errors.md#error-48) parts 6-7 with partSpecifics outside 0-3; [52](errors.md#error-52) unknown part type, or the part has no attribute of this kind.

**Thread-safe:** yes. **4D syntax:** `CT GET CHART TEXT ATTRIBUTES(&L;&L;&L;&L;&L;&L;&L;&L)`

**In the manual's samples:** [chart part](../04-chart-types.md#sample-chart-part)

### CT SET CHART TEXT ATTRIBUTES

`CT SET CHART TEXT ATTRIBUTES (area; object; partType; partSpecifics; fontID; fontSize; style; color)`

Sets the font, size, style and colour of the text of a chart part.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `partType` | Integer | Part type: 1 plot area, 2 legend, 3 axis, 4 axis labels, 5 axis title, 6 major grid lines, 7 minor grid lines, 8 series (pie: slice), 9 value labels; extensions 10 trend line, 13 pie leader lines. Parts with text: 2 legend, 3 and 4 axis labels, 5 axis title, 8 and 9 value labels of the series. |
| `partSpecifics` | Longint | Part specifics: for parts 3-7 the axis (0 category, 1 series, 2 values, 3 second values axis); for parts 8, 9 and 10 the series number x 100 (pie charts: category number x 100); for part 1 on a 3D chart, 1-3 selects one of the three walls; ignored for parts 2 and 13. |
| `fontID` | Integer | Font number; -1: no change. |
| `fontSize` | Integer | Size in points (values below 1 become 1); -1: no change. |
| `style` | Integer | Style bits: 0 plain, 1 bold, 2 italic, 4 underline, 8 outline, 16 shadow; -1: no change. |
| `color` | Longint | Text colour; -1: no change. |

- Parts 3 and 4 share the same label text style of the axis.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) parts 8-10 with a series number (partSpecifics / 100) out of range; [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) parts 3-5 with partSpecifics outside 0-3; [48](errors.md#error-48) parts 6-7 with partSpecifics outside 0-3; [52](errors.md#error-52) unknown part type, or the part has no attribute of this kind.

**Thread-safe:** yes. **4D syntax:** `CT SET CHART TEXT ATTRIBUTES(&L;&L;&L;&L;&L;&L;&L;&L)`

**In the manual's samples:** [chart part](../04-chart-types.md#sample-chart-part)

### CT GET CHART LINE ATTRIBUTES

`CT GET CHART LINE ATTRIBUTES (area; object; partType; partSpecifics; pattern; color; lineWidth)`

Returns the line pattern, colour and width of a chart part.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `partType` | Integer | Part type: 1 plot area, 2 legend, 3 axis, 4 axis labels, 5 axis title, 6 major grid lines, 7 minor grid lines, 8 series (pie: slice), 9 value labels; extensions 10 trend line, 13 pie leader lines. Parts with a line: 1 plot border (not 3D walls), 2 legend border, 3 axis line and ticks, 6, 7, 8 series line, 10 trend line, 13 pie leader lines (one style per chart). |
| `partSpecifics` | Longint | Part specifics: for parts 3-7 the axis (0 category, 1 series, 2 values, 3 second values axis); for parts 8, 9 and 10 the series number x 100 (pie charts: category number x 100); for part 1 on a 3D chart, 1-3 selects one of the three walls; ignored for parts 2 and 13. |
| `pattern` | Integer (output) | Line pattern, 1-36 (1 none, 3 solid). |
| `color` | Longint (output) | Line colour. |
| `lineWidth` | Real (output) | Line width in points (Real). |

- On error, output parameters receive -32000.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) parts 8-10 with a series number (partSpecifics / 100) out of range; [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) parts 3-5 with partSpecifics outside 0-3; [48](errors.md#error-48) parts 6-7 with partSpecifics outside 0-3; [52](errors.md#error-52) unknown part type, or the part has no attribute of this kind.

**Thread-safe:** yes. **4D syntax:** `CT GET CHART LINE ATTRIBUTES(&L;&L;&L;&L;&L;&L;&8)`

### CT SET CHART LINE ATTRIBUTES

`CT SET CHART LINE ATTRIBUTES (area; object; partType; partSpecifics; pattern; color; lineWidth)`

Sets the line pattern, colour and width of a chart part.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `partType` | Integer | Part type: 1 plot area, 2 legend, 3 axis, 4 axis labels, 5 axis title, 6 major grid lines, 7 minor grid lines, 8 series (pie: slice), 9 value labels; extensions 10 trend line, 13 pie leader lines. Parts with a line: 1 plot border (not 3D walls), 2 legend border, 3 axis line and ticks, 6, 7, 8 series line, 10 trend line, 13 pie leader lines (one style per chart). |
| `partSpecifics` | Longint | Part specifics: for parts 3-7 the axis (0 category, 1 series, 2 values, 3 second values axis); for parts 8, 9 and 10 the series number x 100 (pie charts: category number x 100); for part 1 on a 3D chart, 1-3 selects one of the three walls; ignored for parts 2 and 13. |
| `pattern` | Integer | Line pattern, 1-36; -1: no change. |
| `color` | Longint | Line colour; -1: no change. |
| `lineWidth` | Real | Width in points; -1: no change. |

- Trend lines (part 10) default to the series colour, dashed, 1.5 pt; leader lines (part 13) to grey, 0.75 pt.

**Difference from the legacy plugin:** Extension: part types 10 (trend lines), 11 (waterfall connector lines), 12 (box plot median and whiskers) and 13 (pie leader lines) (docs/chart-extensions.md).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) parts 8-10 with a series number (partSpecifics / 100) out of range; [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) parts 3-5 with partSpecifics outside 0-3; [48](errors.md#error-48) parts 6-7 with partSpecifics outside 0-3; [52](errors.md#error-52) unknown part type, or the part has no attribute of this kind.

**Thread-safe:** yes. **4D syntax:** `CT SET CHART LINE ATTRIBUTES(&L;&L;&L;&L;&L;&L;&8)`

**In the manual's samples:** [chart part](../04-chart-types.md#sample-chart-part)

### CT GET VALUE ATTRIBUTES

`CT GET VALUE ATTRIBUTES (area; object; position; display; orientation; format)`

Returns how data values are labelled on a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `position` | Integer (output) | Position of the value labels: 0 none, 1 outside top, 2 outside bottom, 3 inside top, 4 inside middle, 5 inside bottom, 6 on the axis (drawn like 4), 8 left, 9 right, 10 under (8-10 only on vertical charts; drawn like 4 otherwise). |
| `display` | Integer (output) | What the label shows: 1 the value, 2 the percentage, 3 the category, 4 value and percentage, 5 category and percentage. |
| `orientation` | Integer (output) | Orientation: 0 standard, 1 vertical (stacked letters), 2 rotated right, 3 rotated left. |
| `format` | Alpha (output) | Display format of the value (a number format, or a date format when values are dates). |

- On error, output parameters receive -32000. format receives an empty string.
- Defaults: position 0, display 1, orientation 0, empty format.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET VALUE ATTRIBUTES(&L;&L;&L;&L;&L;&T)`

### CT SET VALUE ATTRIBUTES

`CT SET VALUE ATTRIBUTES (area; object; position; display; orientation; format)`

Sets how data values are labelled on a chart: where the labels go, what they show, their orientation and format.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `position` | Integer | Position of the value labels: 0 none, 1 outside top, 2 outside bottom, 3 inside top, 4 inside middle, 5 inside bottom, 6 on the axis (drawn like 4), 8 left, 9 right, 10 under (8-10 only on vertical charts; drawn like 4 otherwise). -1: no change. |
| `display` | Integer | What the label shows: 1 the value, 2 the percentage, 3 the category, 4 value and percentage, 5 category and percentage. -1: no change. |
| `orientation` | Integer | Orientation: 0 standard, 1 vertical (stacked letters), 2 rotated right, 3 rotated left. -1: no change. |
| `format` | Alpha | Display format, always replaced (pass "" for the default). |

- Percentages are of the category total across series (pie: of the pie's total).
- On a pie chart, positions 3-5 place labels inside the slices; other non-zero positions place them outside.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT SET VALUE ATTRIBUTES(&L;&L;&L;&L;&L;&T)`

**In the manual's samples:** [axes](../04-chart-types.md#sample-axes), [pie](../04-chart-types.md#sample-pie)

### CT SHOW GRID LINES

`CT SHOW GRID LINES (area; object; axis; grid; visible)`

Shows or hides the major or minor grid lines of one axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `axis` | Integer | Axis: 0 category (X), 1 series (3D charts), 2 values (Y), 3 second values axis (extension). |
| `grid` | Integer | 0 minor grid lines, 1 major grid lines. |
| `visible` | Integer | 0 hide, any other value show. |

- Grid line style: CT SET CHART LINE ATTRIBUTES with part 6 (major) or 7 (minor).

**Difference from the legacy plugin:** Extension: axis 3 is the second values axis (docs/chart-extensions.md).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) axis not 0-3; [48](errors.md#error-48) grid not 0 or 1.

**Thread-safe:** yes. **4D syntax:** `CT SHOW GRID LINES(&L;&L;&L;&L;&L)`

**In the manual's samples:** [axes](../04-chart-types.md#sample-axes)

### CT GET AXIS ATTRIBUTES

`CT GET AXIS ATTRIBUTES (area; object; axis; minorTick; majorTick; location; reverse)`

Returns the tick marks, crossing location and direction of one axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `axis` | Integer | Axis: 0 category (X), 1 series (3D charts), 2 values (Y), 3 second values axis (extension). |
| `minorTick` | Integer (output) | Minor tick marks: 0 none, 1 inside, 2 outside, 3 cross. |
| `majorTick` | Integer (output) | Major tick marks: 0 none, 1 inside, 2 outside, 3 cross. |
| `location` | Real (output) | Where the category axis crosses the values axis, in values-axis units (0: default). |
| `reverse` | Integer (output) | 1 reversed, 0 normal. |

- On error, output parameters receive -32000.
- Defaults: minor 0, major 2, location 0, reverse 0.

**Difference from the legacy plugin:** Extension: axis 3 is the second values axis (docs/chart-extensions.md).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) axis not 0-3.

**Thread-safe:** yes. **4D syntax:** `CT GET AXIS ATTRIBUTES(&L;&L;&L;&L;&L;&8;&L)`

### CT SET AXIS ATTRIBUTES

`CT SET AXIS ATTRIBUTES (area; object; axis; minorTick; majorTick; location; reverse)`

Sets the tick marks, crossing location and direction of one axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `axis` | Integer | Axis: 0 category (X), 1 series (3D charts), 2 values (Y), 3 second values axis (extension). |
| `minorTick` | Integer | Minor tick marks: 0 none, 1 inside, 2 outside, 3 cross. -1: no change. |
| `majorTick` | Integer | Major tick marks: 0 none, 1 inside, 2 outside, 3 cross. -1: no change. |
| `location` | Real | Value on the values axis where the category axis is drawn; 0 keeps the default (the zero line for column, area and picture charts, the plot edge otherwise). Always stored (no -1 shortcut). |
| `reverse` | Integer | 1 reverse the axis (categories run backwards, values run top-down), 0 normal; -1: no change. |

- In this implementation location is used only for the category axis of 2D category charts.
- On the second values axis, inside and outside ticks are mirrored because it sits on the far side.

**Difference from the legacy plugin:** Extension: axis 3 is the second values axis (docs/chart-extensions.md).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) axis not 0-3.

**Thread-safe:** yes. **4D syntax:** `CT SET AXIS ATTRIBUTES(&L;&L;&L;&L;&L;&8;&L)`

### CT GET LABEL ATTRIBUTES

`CT GET LABEL ATTRIBUTES (area; object; axis; position; orientation; format{; frequency})`

Returns the position, orientation, format and frequency of the labels of one axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `axis` | Integer | Axis: 0 category (X), 1 series (3D charts), 2 values (Y), 3 second values axis (extension). |
| `position` | Integer (output) | Label position: 0 none, 1 top, 2 left, 3 bottom, 4 right. Top/bottom apply to a horizontal axis, left/right to a vertical one; otherwise labels stay on the default side. |
| `orientation` | Integer (output) | Label orientation: 0 normal, 1 vertical, 2 rotated right, 3 rotated left, 4 staggered, 5 wrap around (4 and 5 only along a horizontal axis; elsewhere drawn as normal). |
| `format` | String (output) | Display format of the labels (number or date format). |
| `frequency` (optional) | Integer (output) | Optional. One label shown every n categories (1-255), or -1 for automatic. Values axes (2, 3) return -32000. |

- On error, output parameters receive -32000.
- Defaults: position 3 (bottom) for axes 0-2, 4 (right) for axis 3; orientation 0; frequency 1.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) axis not 0-3.

**Thread-safe:** yes. **4D syntax:** `CT GET LABEL ATTRIBUTES(&L;&L;&L;&L;&L;&T;&L)`

### CT SET LABEL ATTRIBUTES

`CT SET LABEL ATTRIBUTES (area; object; axis; position; orientation; format{; frequency})`

Sets the position, orientation, format and frequency of the labels of one axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `axis` | Integer | Axis: 0 category (X), 1 series (3D charts), 2 values (Y), 3 second values axis (extension). |
| `position` | Integer | Label position: 0 none, 1 top, 2 left, 3 bottom, 4 right. Top/bottom apply to a horizontal axis, left/right to a vertical one; otherwise labels stay on the default side. -1: no change. |
| `orientation` | Integer | Label orientation: 0 normal, 1 vertical, 2 rotated right, 3 rotated left, 4 staggered, 5 wrap around (4 and 5 only along a horizontal axis; elsewhere drawn as normal). -1: no change. |
| `format` | String | Display format, always replaced ("" for the default). |
| `frequency` (optional) | Integer | Optional. Category and series axes only: show one label in n, clamped to 1-255; 0 (also an omitted parameter) means 1; -1 picks the smallest step at which labels do not overlap. Ignored for values axes. |

- 3D charts use the frequency but always place labels on their default side.

**Difference from the legacy plugin:** Axis 3 is the second values axis (an extension). Staggered (4) and Wrap around (5) apply to labels along a horizontal axis; elsewhere they draw as Normal. 3D charts use the frequency but always place labels on their default side.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) axis not 0-3.

**Thread-safe:** yes. **4D syntax:** `CT SET LABEL ATTRIBUTES(&L;&L;&L;&L;&L;&T;&L)`

**In the manual's samples:** [axes](../04-chart-types.md#sample-axes)

### CT GET TITLE ATTRIBUTES

`CT GET TITLE ATTRIBUTES (area; object; axis; position; orientation; title)`

Returns the position, orientation and text of the title of one axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `axis` | Integer | Axis: 0 category (X), 1 series (3D charts), 2 values (Y), 3 second values axis (extension). |
| `position` | Integer (output) | Title position: 0 none, 1 top, 2 left, 3 bottom, 4 right. |
| `orientation` | Integer (output) | Title orientation: 0 normal, 1 vertical (stacked letters), 2 rotated right, 3 rotated left. |
| `title` | String (output) | Title text. |

- On error, output parameters receive -32000. title receives an empty string.

**Difference from the legacy plugin:** Extension: axis 3 is the second values axis (docs/chart-extensions.md).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) axis not 0-3.

**Thread-safe:** yes. **4D syntax:** `CT GET TITLE ATTRIBUTES(&L;&L;&L;&L;&L;&T)`

### CT SET TITLE ATTRIBUTES

`CT SET TITLE ATTRIBUTES (area; object; axis; position; orientation; title)`

Sets the position, orientation and text of the title of one axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `axis` | Integer | Axis: 0 category (X), 1 series (3D charts), 2 values (Y), 3 second values axis (extension). |
| `position` | Integer | Title position: 0 none, 1 top, 2 left, 3 bottom, 4 right. -1: no change. |
| `orientation` | Integer | Title orientation: 0 normal, 1 vertical (stacked letters), 2 rotated right, 3 rotated left. -1: no change. |
| `title` | String | Title text, always replaced; cut to 255 characters. |

- A title is drawn only when its position is not 0 and its text is not empty; the default position is 0.
- Title font: CT SET CHART TEXT ATTRIBUTES with part 5.

**Difference from the legacy plugin:** Extension: axis 3 is the second values axis (docs/chart-extensions.md).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [47](errors.md#error-47) axis not 0-3.

**Thread-safe:** yes. **4D syntax:** `CT SET TITLE ATTRIBUTES(&L;&L;&L;&L;&L;&T)`

**In the manual's samples:** [first chart](../01-getting-started.md#sample-first-chart), [axes](../04-chart-types.md#sample-axes), [column options](../04-chart-types.md#sample-column-options), [xy](../04-chart-types.md#sample-xy)

### CT GET LEGEND ATTRIBUTES

`CT GET LEGEND ATTRIBUTES (area; object; display; orientation; reverseOrder; reverseKey; location; horizOffset; vertOffset)`

Returns the display settings of a chart's legend.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `display` | Integer (output) | 1 shown, 0 hidden. |
| `orientation` | Integer (output) | 1 vertical (items stacked), 0 horizontal (items in a row). |
| `reverseOrder` | Integer (output) | 1 items in reverse order, 0 normal. |
| `reverseKey` | Integer (output) | 1 key drawn after the text, 0 before it. |
| `location` | Integer (output) | Location: 0 at an offset from the chart's top-left corner, 1 top left, 2 bottom left, 3 top right, 4 bottom right, 5 left, 6 right, 7 top, 8 bottom. |
| `horizOffset` | Integer (output) | Horizontal offset in points (used with location 0). |
| `vertOffset` | Integer (output) | Vertical offset in points (used with location 0). |

- On error, output parameters receive -32000.
- Defaults: display 1 (0 for 3D charts), orientation 1, location 6, offsets 0.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET LEGEND ATTRIBUTES(&L;&L;&L;&L;&L;&L;&L;&L;&L)`

### CT SET LEGEND ATTRIBUTES

`CT SET LEGEND ATTRIBUTES (area; object; display; orientation; reverseOrder; reverseKey; location; horizOffset; vertOffset)`

Sets whether and where a chart's legend is shown, its layout and item order.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `display` | Integer | 1 show, 0 hide; -1: no change. |
| `orientation` | Integer | 1 vertical, 0 horizontal; -1: no change. |
| `reverseOrder` | Integer | 1 reverse the item order; -1: no change. |
| `reverseKey` | Integer | 1 put the key after the text; -1: no change. |
| `location` | Integer | Location: 0 at an offset from the chart's top-left corner, 1 top left, 2 bottom left, 3 top right, 4 bottom right, 5 left, 6 right, 7 top, 8 bottom. -1: no change. |
| `horizOffset` | Integer | Horizontal offset in points from the chart's left edge; stored only when the location is 0. |
| `vertOffset` | Integer | Vertical offset in points from the chart's top edge; stored only when the location is 0. |

- Legend items are the series, or the categories for a pie chart.
- Locations 1-8 take room from the plot; location 0 overlays the legend.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT SET LEGEND ATTRIBUTES(&L;&L;&L;&L;&L;&L;&L;&L;&L)`

**In the manual's samples:** [3d](../04-chart-types.md#sample-3d), [axes](../04-chart-types.md#sample-axes), [column options](../04-chart-types.md#sample-column-options)

### CT Get legend text

`CT Get legend text (area; object; legendItem) → Text`

Returns the text of one legend item: the custom text if one was set, otherwise the series label (category label for a pie chart).

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `legendItem` | Integer | Item number, from 1 to the number of series (categories for a pie chart). |

**Returns** (Text): The item's text; empty string on error.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) legendItem out of range; [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT Get legend text(&L;&L;&L):T`

### CT SET LEGEND TEXT

`CT SET LEGEND TEXT (area; object; legendItem; legendtext)`

Replaces the text shown for one legend item without changing the chart data.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `legendItem` | Integer | Item number, from 1 to the number of series (categories for a pie chart). |
| `legendtext` | Text | Text to display. |

- Only the legend changes; series labels on axes are unaffected.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) legendItem out of range; [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT SET LEGEND TEXT(&L;&L;&L;&T)`

### CT GET REAL SCALE

`CT GET REAL SCALE (area; object; minAuto; maxAuto; majIncrAuto; minIncrAuto; minimum; maximum; majorIncr; minorIncr)`

Returns the numeric scale settings of the values axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `minAuto` | Integer (output) | 1 if the minimum is automatic, 0 if manual. |
| `maxAuto` | Integer (output) | 1 if the maximum is automatic, 0 if manual. |
| `majIncrAuto` | Integer (output) | 1 if the major increment is automatic, 0 if manual. |
| `minIncrAuto` | Integer (output) | 1 if the minor increment is automatic, 0 if manual. |
| `minimum` | Real (output) | Manual minimum. |
| `maximum` | Real (output) | Manual maximum. |
| `majorIncr` | Real (output) | Manual major increment (distance between major ticks/labels). |
| `minorIncr` | Real (output) | Manual minor increment. |

- On error, output parameters receive -32000.
- Defaults: all automatic; minimum 0, maximum 100, major 10, minor 2.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET REAL SCALE(&L;&L;&L;&L;&L;&L;&8;&8;&8;&8)`

### CT SET REAL SCALE

`CT SET REAL SCALE (area; object; minAuto; maxAuto; majIncrAuto; minIncrAuto; minimum; maximum; majorIncr; minorIncr)`

Sets the numeric scale (limits and tick increments) of the values axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `minAuto` | Integer | 1 automatic minimum, 0 use the value given; -1: no change. |
| `maxAuto` | Integer | 1 automatic maximum, 0 use the value given; -1: no change. |
| `majIncrAuto` | Integer | 1 automatic major increment, 0 use the value given; -1: no change. |
| `minIncrAuto` | Integer | 1 automatic minor increment, 0 use the value given; -1: no change. |
| `minimum` | Real | Minimum, always stored. |
| `maximum` | Real | Maximum, always stored. |
| `majorIncr` | Real | Major increment; stored only when greater than 0. |
| `minorIncr` | Real | Minor increment; stored only when greater than 0. |

- A manual value is used only when its auto flag is 0; a manual increment that would give too many ticks (over 200 major or 1000 minor) falls back to the automatic one.
- There is no axis parameter: the second values axis (extension) is always scaled automatically.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [66](errors.md#error-66) minimum and maximum both manual and maximum not greater than minimum; the auto flags passed are still applied.

**Thread-safe:** yes. **4D syntax:** `CT SET REAL SCALE(&L;&L;&L;&L;&L;&L;&8;&8;&8;&8)`

**In the manual's samples:** [axes](../04-chart-types.md#sample-axes)

### CT GET X REAL SCALE

`CT GET X REAL SCALE (area; object; minAuto; maxAuto; majIncrAuto; minIncrAuto; minimum; maximum; majorIncr; minorIncr)`

Returns the numeric scale settings of the X axis (category axis) of an XY chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `minAuto` | Integer (output) | 1 if the minimum is automatic, 0 if manual. |
| `maxAuto` | Integer (output) | 1 if the maximum is automatic, 0 if manual. |
| `majIncrAuto` | Integer (output) | 1 if the major increment is automatic, 0 if manual. |
| `minIncrAuto` | Integer (output) | 1 if the minor increment is automatic, 0 if manual. |
| `minimum` | Real (output) | Manual minimum. |
| `maximum` | Real (output) | Manual maximum. |
| `majorIncr` | Real (output) | Manual major increment (distance between major ticks/labels). |
| `minorIncr` | Real (output) | Manual minor increment. |

- On error, output parameters receive -32000.
- Defaults: all automatic; minimum 0, maximum 100, major 10, minor 2.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET X REAL SCALE(&L;&L;&L;&L;&L;&L;&8;&8;&8;&8)`

### CT SET X REAL SCALE

`CT SET X REAL SCALE (area; object; minAuto; maxAuto; majIncrAuto; minIncrAuto; minimum; maximum; majorIncr; minorIncr)`

Sets the numeric scale (limits and tick increments) of the X axis (category axis) of an XY chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `minAuto` | Integer | 1 automatic minimum, 0 use the value given; -1: no change. |
| `maxAuto` | Integer | 1 automatic maximum, 0 use the value given; -1: no change. |
| `majIncrAuto` | Integer | 1 automatic major increment, 0 use the value given; -1: no change. |
| `minIncrAuto` | Integer | 1 automatic minor increment, 0 use the value given; -1: no change. |
| `minimum` | Real | Minimum, always stored. |
| `maximum` | Real | Maximum, always stored. |
| `majorIncr` | Real | Major increment; stored only when greater than 0. |
| `minorIncr` | Real | Minor increment; stored only when greater than 0. |

- A manual value is used only when its auto flag is 0; a manual increment that would give too many ticks falls back to the automatic one.
- In this implementation the X scale is used by XY charts (type 8), whose categories are numbers or dates.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [66](errors.md#error-66) minimum and maximum both manual and maximum not greater than minimum; the auto flags passed are still applied.

**Thread-safe:** yes. **4D syntax:** `CT SET X REAL SCALE(&L;&L;&L;&L;&L;&L;&8;&8;&8;&8)`

**In the manual's samples:** [xy](../04-chart-types.md#sample-xy)

### CT GET DATE SCALE

`CT GET DATE SCALE (area; object; minAuto; maxAuto; majIncrAuto; minIncrAuto; minimum; maximum; majIncrType; majIncr; minIncrType; minIncr)`

Returns the date scale (limits and tick increments) of the values axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `minAuto` | Integer (output) | 1 if the minimum is automatic, 0 if manual. |
| `maxAuto` | Integer (output) | 1 if the maximum is automatic, 0 if manual. |
| `majIncrAuto` | Integer (output) | 1 if the major increment is automatic, 0 if manual. |
| `minIncrAuto` | Integer (output) | 1 if the minor increment is automatic, 0 if manual. |
| `minimum` | Date (output) | Manual minimum date. |
| `maximum` | Date (output) | Manual maximum date. |
| `majIncrType` | Integer (output) | Major increment unit: 1 days, 2 months, 3 years, 4 weeks. |
| `majIncr` | Integer (output) | Number of units between major ticks. |
| `minIncrType` | Integer (output) | Minor increment unit: 1 days, 2 months, 3 years, 4 weeks. |
| `minIncr` | Integer (output) | Number of units between minor ticks. |

- On error, integer outputs receive -32000 and the dates are empty (!00-00-00!).
- Defaults: all automatic, unit 1 (days), increment 1.
- In this implementation the values-axis date scale is stored and returned, but drawing of the values axis uses the real scale (CT SET REAL SCALE).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET DATE SCALE(&L;&L;&L;&L;&L;&L;&D;&D;&L;&L;&L;&L)`

### CT SET DATE SCALE

`CT SET DATE SCALE (area; object; minAuto; maxAuto; majIncrAuto; minIncrAuto; minimum; maximum; majIncrType; majorIncr; minIncrType; minorIncr)`

Sets the date scale (limits and tick increments) of the values axis of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `minAuto` | Integer | 1 automatic minimum, 0 manual; -1: no change. |
| `maxAuto` | Integer | 1 automatic maximum, 0 manual; -1: no change. |
| `majIncrAuto` | Integer | 1 automatic major increment, 0 manual; -1: no change. |
| `minIncrAuto` | Integer | 1 automatic minor increment, 0 manual; -1: no change. |
| `minimum` | Date | Minimum date, always stored. |
| `maximum` | Date | Maximum date, always stored. |
| `majIncrType` | Integer | Major increment unit: 1 days, 2 months, 3 years, 4 weeks. Stored only when greater than 0. |
| `majorIncr` | Integer | Units between major ticks; stored only when greater than 0. |
| `minIncrType` | Integer | Minor increment unit: 1 days, 2 months, 3 years, 4 weeks. Stored only when greater than 0. |
| `minorIncr` | Integer | Units between minor ticks; stored only when greater than 0. |

- Defaults: all automatic, unit 1 (days), increment 1.
- In this implementation the values-axis date scale is stored and returned, but drawing of the values axis uses the real scale (CT SET REAL SCALE).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT SET DATE SCALE(&L;&L;&L;&L;&L;&L;&D;&D;&L;&L;&L;&L)`

### CT GET X DATE SCALE

`CT GET X DATE SCALE (area; object; minAuto; maxAuto; majIncrAuto; minIncrAuto; minimum; maximum; majIncrType; majIncr; minIncrType; minorIncr)`

Returns the date scale (limits and tick increments) of the X axis of an XY chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `minAuto` | Integer (output) | 1 if the minimum is automatic, 0 if manual. |
| `maxAuto` | Integer (output) | 1 if the maximum is automatic, 0 if manual. |
| `majIncrAuto` | Integer (output) | 1 if the major increment is automatic, 0 if manual. |
| `minIncrAuto` | Integer (output) | 1 if the minor increment is automatic, 0 if manual. |
| `minimum` | Date (output) | Manual minimum date. |
| `maximum` | Date (output) | Manual maximum date. |
| `majIncrType` | Integer (output) | Major increment unit: 1 days, 2 months, 3 years, 4 weeks. |
| `majIncr` | Integer (output) | Number of units between major ticks. |
| `minIncrType` | Integer (output) | Minor increment unit: 1 days, 2 months, 3 years, 4 weeks. |
| `minorIncr` | Integer (output) | Number of units between minor ticks. |

- On error, integer outputs receive -32000 and the dates are empty (!00-00-00!).
- Defaults: all automatic, unit 1 (days), increment 1.
- Used for the X axis of an XY chart whose categories are dates; minor date increments are stored but no minor ticks are drawn.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET X DATE SCALE(&L;&L;&L;&L;&L;&L;&D;&D;&L;&L;&L;&L)`

### CT SET X DATE SCALE

`CT SET X DATE SCALE (area; object; minAuto; maxAuto; majIncrAuto; minIncrAuto; minimum; maximum; majIncrType; majorIncr; minIncrType; minorIncr)`

Sets the date scale (limits and tick increments) of the X axis of an XY chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `minAuto` | Integer | 1 automatic minimum, 0 manual; -1: no change. |
| `maxAuto` | Integer | 1 automatic maximum, 0 manual; -1: no change. |
| `majIncrAuto` | Integer | 1 automatic major increment, 0 manual; -1: no change. |
| `minIncrAuto` | Integer | 1 automatic minor increment, 0 manual; -1: no change. |
| `minimum` | Date | Minimum date, always stored. |
| `maximum` | Date | Maximum date, always stored. |
| `majIncrType` | Integer | Major increment unit: 1 days, 2 months, 3 years, 4 weeks. Stored only when greater than 0. |
| `majorIncr` | Integer | Units between major ticks; stored only when greater than 0. |
| `minIncrType` | Integer | Minor increment unit: 1 days, 2 months, 3 years, 4 weeks. Stored only when greater than 0. |
| `minorIncr` | Integer | Units between minor ticks; stored only when greater than 0. |

- Defaults: all automatic, unit 1 (days), increment 1.
- Used for the X axis of an XY chart whose categories are dates; minor date increments are stored but no minor ticks are drawn.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT SET X DATE SCALE(&L;&L;&L;&L;&L;&L;&D;&D;&L;&L;&L;&L)`

### CT GET DEPTH

`CT GET DEPTH (area; object; horizontal; vertical)`

Returns the depth effect (pseudo-3D offset) of a 2D chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `horizontal` | Integer (output) | Horizontal depth offset in points (0-100). |
| `vertical` | Integer (output) | Vertical depth offset in points (0-100). |

- On error, output parameters receive -32000.
- Defaults: 0 and 0 (flat).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET DEPTH(&L;&L;&L;&L)`

### CT SET DEPTH

`CT SET DEPTH (area; object; horizontal; vertical)`

Gives a 2D chart a depth effect: bars and areas get side and top faces offset by the given amounts.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `horizontal` | Integer | Horizontal offset in points, clamped to 0-100. |
| `vertical` | Integer | Vertical offset in points, clamped to 0-100. |

- The plot area is narrowed by the horizontal depth.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [55](errors.md#error-55) the chart is a 3D type (100-105); [66](errors.md#error-66) a value of -32000 or less.

**Thread-safe:** yes. **4D syntax:** `CT SET DEPTH(&L;&L;&L;&L)`

### CT GET 3D VIEW

`CT GET 3D VIEW (area; object; rotation; elevation)`

Returns the viewing angles of a 3D chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `rotation` | Real (output) | Rotation in degrees (0-90). |
| `elevation` | Real (output) | Elevation in degrees (0-90). |

- On error, output parameters receive -32000.
- Defaults: rotation 30, elevation 20. Works for any chart type.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET 3D VIEW(&L;&L;&8;&8)`

### CT SET 3D VIEW

`CT SET 3D VIEW (area; object; rotation; elevation)`

Sets the rotation and elevation from which a 3D chart is viewed.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `rotation` | Real | Rotation in degrees, 0-90. |
| `elevation` | Real | Elevation in degrees, 0-90. |

**Difference from the legacy plugin:** Extension: rotation accepts 0-360 degrees (legacy 0-90); elevation stays 0-90. Walls and axis labels follow the rotation; Option/Alt-drag in an enterable area turns and tilts a 3D chart, one undo step per drag (docs/chart-extensions.md).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [55](errors.md#error-55) the chart is not a 3D type (100-105); [66](errors.md#error-66) rotation or elevation outside 0-90.

**Thread-safe:** yes. **4D syntax:** `CT SET 3D VIEW(&L;&L;&8;&8)`

**In the manual's samples:** [3d](../04-chart-types.md#sample-3d)

### CT GET CHART PART

`CT GET CHART PART (area; object; partType; partSpecifics)`

Returns the chart part the user last clicked (or double-clicked) in the chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `partType` | Integer (output) | Part type: 1 plot area, 2 legend, 3 axis, 4 axis labels, 5 axis title, 6 major grid lines, 7 minor grid lines, 8 series (pie: slice), 9 value labels; extensions 10 trend line, 13 pie leader lines. 0 when no part has been clicked. |
| `partSpecifics` | Longint (output) | Specifics of that part: the axis number for axis, label, title and grid parts; series number x 100 for series and value labels (pie: category x 100), possibly plus a small face number for faces of 3D or depth bars; category x 100 for pie leader lines. |

- On error, output parameters receive -32000.
- The selection is recorded by clicks in an area shown on a form; offscreen areas return 0, 0 unless a part was stored in the document.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET CHART PART(&L;&L;&L;&L)`

### CT GET CHART OPTIONS

`CT GET CHART OPTIONS (area; object; options)`

Fills an array with the type-specific options of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `options` | Integer array (output) | Integer (or Longint/Real) array receiving the options; resized. Legacy elements by chart type (defaults in brackets). Area 1, scatter 5: 1 orientation (0 vertical, 1 horizontal), 2 stacking (0 normal, 1 stacked, 2 stacked proportional) [0,0]. Column 2: 1, 2 as area, 3 overlap % (0-100), 4 gap % (0-100) [0,0,0,30]. Line 4: 1, 2 as area, 3 show points 0/1 [0,0,1]. Picture 3: 1-4 as column, 5 horizontal alignment (0 left, 1 centre, 2 right), 6 vertical alignment (0 top, 1 centre, 2 bottom), 7 horizontal and 8 vertical display (0 clipped, 1 stretched, 2 repeated) [0,0,0,30,1,2,1,2]. Pie 6: 1 start angle in degrees (0-360) [0]. Polar 7: none. XY 8: 1 points (0 none, 1 circles, 2 squares, 3 stars), 2 lines (0 none, 1 straight, 2 arrows), 3 regression line 0/1 [1,1,0]. 3D column 100: 1 category % of (0 width, 1 gap), 2 series % of (0 width, 1 gap), 3 category %, 4 series %, 5 sides (0 all, 1 tops only) [0,0,70,70,0]. 3D line 101 / 3D area 102: 1 series % of, 2 series % [0,70]. 3D surface 103: 1 sides (0 all, 1 tops only) [0]. 3D triangle 104: 1 flipped 0/1, 2 plot zero values 0/1, 3 series % of, 4 series % [0,0,0,70]. 3D spike 105: 1 head (0 oval, 1 square) [0]. Extension block, elements 21-40 (same meaning for every type): 21 logarithmic values axis 0/1, 22 logarithmic second values axis 0/1, 23 line shape (0 straight, 1 smooth, 2 step), 24 point markers (0 legacy, 1 none, 2 circle, 3 square, 4 diamond, 5 triangle), 25 trend line (0 none, 1 linear regression, 2 moving average), 26 moving-average period (0 = 3, or 2-100), 27 pie hole % of radius (0-90), 28 column corner radius in points (0-20), 29 pie leader lines 0/1, 30 bit mask of series (1-31) on the second values axis, 31 bit mask of column-chart series drawn as lines, 32 default series colours (0 plugin default, 1 classic Macintosh, 2 colour-blind safe, 3 greys, 4 pastel). Elements 9-20 are unused. |

- The array has the type's legacy length (0 to 8 elements), or 40 elements when any extension element (21-40) is non-zero.
- Stored but not used for drawing in this implementation: picture options 5-6 (and 7-8 except the value 2), 3D column options 1-2, the "series % of" option of 3D line, 3D area and 3D triangle charts.

**Difference from the legacy plugin:** Returns the legacy length, or 40 elements when the extension block (21-40, docs/chart-extensions.md) is set.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET CHART OPTIONS(&L;&L;&Y)`

**In the manual's samples:** [column options](../04-chart-types.md#sample-column-options), [pie](../04-chart-types.md#sample-pie)

### CT SET CHART OPTIONS

`CT SET CHART OPTIONS (area; object; options)`

Sets the type-specific options of a chart from an array, including the plugin's extension options (elements 21-40).

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `options` | Integer array | Integer, Longint or Real array. Legacy elements by chart type (defaults in brackets). Area 1, scatter 5: 1 orientation (0 vertical, 1 horizontal), 2 stacking (0 normal, 1 stacked, 2 stacked proportional) [0,0]. Column 2: 1, 2 as area, 3 overlap % (0-100), 4 gap % (0-100) [0,0,0,30]. Line 4: 1, 2 as area, 3 show points 0/1 [0,0,1]. Picture 3: 1-4 as column, 5 horizontal alignment (0 left, 1 centre, 2 right), 6 vertical alignment (0 top, 1 centre, 2 bottom), 7 horizontal and 8 vertical display (0 clipped, 1 stretched, 2 repeated) [0,0,0,30,1,2,1,2]. Pie 6: 1 start angle in degrees (0-360) [0]. Polar 7: none. XY 8: 1 points (0 none, 1 circles, 2 squares, 3 stars), 2 lines (0 none, 1 straight, 2 arrows), 3 regression line 0/1 [1,1,0]. 3D column 100: 1 category % of (0 width, 1 gap), 2 series % of (0 width, 1 gap), 3 category %, 4 series %, 5 sides (0 all, 1 tops only) [0,0,70,70,0]. 3D line 101 / 3D area 102: 1 series % of, 2 series % [0,70]. 3D surface 103: 1 sides (0 all, 1 tops only) [0]. 3D triangle 104: 1 flipped 0/1, 2 plot zero values 0/1, 3 series % of, 4 series % [0,0,0,70]. 3D spike 105: 1 head (0 oval, 1 square) [0]. Extension block, elements 21-40 (same meaning for every type): 21 logarithmic values axis 0/1, 22 logarithmic second values axis 0/1, 23 line shape (0 straight, 1 smooth, 2 step), 24 point markers (0 legacy, 1 none, 2 circle, 3 square, 4 diamond, 5 triangle), 25 trend line (0 none, 1 linear regression, 2 moving average), 26 moving-average period (0 = 3, or 2-100), 27 pie hole % of radius (0-90), 28 column corner radius in points (0-20), 29 pie leader lines 0/1, 30 bit mask of series (1-31) on the second values axis, 31 bit mask of column-chart series drawn as lines, 32 default series colours (0 plugin default, 1 classic Macintosh, 2 colour-blind safe, 3 greys, 4 pastel). Elements 9-20 are unused. |

- Legacy elements missing from a short array take the type's defaults, so read the options first and change only what you need.
- An array shorter than 21 elements leaves the extension block as it was.
- Changing element 32 recolours series that still have the previous palette's colours; colours set explicitly are kept.
- Stored but not used for drawing in this implementation: picture options 5-6 (and 7-8 except the value 2), 3D column options 1-2, the "series % of" option of 3D line, 3D area and 3D triangle charts.

**Difference from the legacy plugin:** Extension: elements 21-40 are a block with the same meaning for every chart type (docs/chart-extensions.md); element 32 chooses the default series colour palette, elements 33-39 are 3D options (lighting, perspective, column shapes, surface colours, smoothing, contours and floor map, floor shadow). Out-of-range extension values set error 52.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [35](errors.md#error-35) options is not a numeric array; [52](errors.md#error-52) an extension element (21-40) is out of range; nothing is changed.

**Thread-safe:** yes. **4D syntax:** `CT SET CHART OPTIONS(&L;&L;&Y)`

**In the manual's samples:** [column options](../04-chart-types.md#sample-column-options), [pie](../04-chart-types.md#sample-pie), [xy](../04-chart-types.md#sample-xy)

### CT Get chart type

`CT Get chart type (area; object) → Integer`

Returns the type code of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |

**Returns** (Integer): The chart type code (1 area, 2 column, 3 picture, 4 line, 5 scatter, 6 pie, 7 polar, 8 XY, 100 3D column, 101 3D line, 102 3D area, 103 3D surface, 104 3D triangle, 105 3D spike.), or -32000 on error.

**Difference from the legacy plugin:** Extension: returns 9 and up for the extension chart types (docs/chart-extensions.md).

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT Get chart type(&L;&L):L`

### CT SET CHART TYPE

`CT SET CHART TYPE (area; object; type)`

Changes the type of an existing chart, keeping its data and styles.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `type` | Integer | Chart type codes: 1 area, 2 column, 3 picture, 4 line, 5 scatter, 6 pie, 7 polar, 8 XY, 100 3D column, 101 3D line, 102 3D area, 103 3D surface, 104 3D triangle, 105 3D spike. |

- The legacy option elements are reset to the new type's defaults; the extension block (21-40) is kept.
- The legend display setting is not changed.

**Difference from the legacy plugin:** Extension: chart types 9 and up (docs/chart-extensions.md); data that doesn't fit the new type sets error 29 or 30 and the chart is unchanged.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [31](errors.md#error-31) invalid chart type.

**Thread-safe:** yes. **4D syntax:** `CT SET CHART TYPE(&L;&L;&L)`

### CT UPDATE CHART

`CT UPDATE CHART (area; object; displayAlert)`

Rebuilds a chart made by CT Chart selection or CT Chart data from the current selection of its table, using the same fields and grouping.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `displayAlert` | Integer | Accepted for compatibility; the implementation does not read it. |

- Charts made by CT Chart arrays have nothing to update: the command does nothing and sets no error.
- Existing styles are kept; new series get palette colours.
- Not thread-safe (reads records).

**Difference from the legacy plugin:** Extension: for the chart types 9 and up, new data that doesn't fit the type sets error 29 or 30 and the chart keeps its data.

**Errors:** [1](errors.md#error-1) area reference is invalid; [6](errors.md#error-6) the table is no longer valid; [7](errors.md#error-7) a field is no longer valid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [28](errors.md#error-28) more than 4096 categories; [30](errors.md#error-30) more than 1024 series; [65](errors.md#error-65) the table's selection is empty.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT UPDATE CHART(&L;&L;&L)`

**In the manual's samples:** [update chart](../05-data.md#sample-update-chart)

### CT Get chart picture

`CT Get chart picture (area; object; partType; partSpecifics) → Picture`

Returns the picture assigned to a series of a chart or, if none, an image of the whole chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `partType` | Integer | 8 (series) to get the picture assigned with CT SET CHART PICTURE; any other value renders the chart. |
| `partSpecifics` | Longint | Series number x 100 (with partType 8). |

**Returns** (Picture): A picture: the series' assigned picture, otherwise the chart rendered alone as PNG at twice its frame size.

- The chart is rendered alone, without selection handles.

**Difference from the legacy plugin:** Returns the chart rendered as PNG when no picture was assigned to the part.

**Errors:** [1](errors.md#error-1) area reference is invalid; [8](errors.md#error-8) the chart could not be rendered; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT Get chart picture(&L;&L;&L;&L):P`

### CT SET CHART PICTURE

`CT SET CHART PICTURE (area; object; partType; partSpecifics; picture)`

Assigns a picture to a series of a chart; picture charts (type 3) draw their bars with it.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `partType` | Integer | Must be 8 (series). |
| `partSpecifics` | Longint | Series number x 100. |
| `picture` | Picture | Picture in a format the plugin can decode (for example PNG or JPEG). |

- In a picture chart the picture is tiled when option 7 or 8 is 2 (repeated), otherwise stretched over the bar; alignment options 5 and 6 are stored but not used.

**Errors:** [1](errors.md#error-1) area reference is invalid; [8](errors.md#error-8) the picture cannot be decoded (checked before the area); [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) series number out of range; [15](errors.md#error-15) object is 0 and nothing is selected; [52](errors.md#error-52) partType is not 8.

**Thread-safe:** yes. **4D syntax:** `CT SET CHART PICTURE(&L;&L;&L;&L;&P)`

### CT EXPLODE PIE

`CT EXPLODE PIE (area; object; category; percentage)`

Pulls one slice, or all slices, of a pie chart away from the centre.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `category` | Integer | Category (slice) number, 1 to the number of categories; 0 or -1 for all slices. |
| `percentage` | Integer | Offset as a percentage of the radius, clamped to 0-100 (0 puts the slice back). |

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [14](errors.md#error-14) category out of range; [15](errors.md#error-15) object is 0 and nothing is selected; [55](errors.md#error-55) the chart is not a pie chart.

**Thread-safe:** yes. **4D syntax:** `CT EXPLODE PIE(&L;&L;&L;&L)`

**In the manual's samples:** [pie](../04-chart-types.md#sample-pie)

### CT GET TIPS ATTRIBUTES

`CT GET TIPS ATTRIBUTES (area; object; axis; toolbar; status; contents; format; formatX; method)`

Returns the tip (hover label) settings of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `axis` | Integer (output) | Axis setting (stored and returned). |
| `toolbar` | Integer (output) | Toolbar setting (stored and returned). |
| `status` | Integer (output) | 0 off, 1 always, 2 on request (while the Ctrl or Command key is held). |
| `contents` | Integer (output) | Contents setting (stored and returned). |
| `format` | Alpha (output) | Display format (stored and returned). |
| `formatX` | Alpha (output) | Display format for X values (stored and returned). |
| `method` | Alpha (output) | Name of a method (stored and returned). |

- On error, output parameters receive -32000. Text outputs receive empty strings.
- All values default to 0 or empty.

**Difference from the legacy plugin:** Stored; tips are shown in the interactive area as a hover label.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET TIPS ATTRIBUTES(&L;&L;&L;&L;&L;&L;&T;&T;&T)`

### CT SET TIPS ATTRIBUTES

`CT SET TIPS ATTRIBUTES (area; object; axis; toolBar; status; contents; format; formatX; method)`

Sets the tip (hover label) settings of a chart.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `axis` | Integer | Axis setting (stored and returned). -1: no change. |
| `toolBar` | Integer | Toolbar setting (stored and returned). -1: no change. |
| `status` | Integer | 0 off, 1 always, 2 on request (while the Ctrl or Command key is held). -1: no change. |
| `contents` | Integer | Contents setting (stored and returned). -1: no change. |
| `format` | Alpha | Display format (stored and returned). Always replaced. |
| `formatX` | Alpha | Display format for X values (stored and returned). Always replaced. |
| `method` | Alpha | Name of a method (stored and returned). Always replaced. |

- The settings are stored in the document. In an area on a form, when status is 1 (or 2 with Ctrl/Command held), hovering a series shows the series name; the other settings are kept but not used by that hover label.

**Difference from the legacy plugin:** Stored; tips are shown in the interactive area as a hover label.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT SET TIPS ATTRIBUTES(&L;&L;&L;&L;&L;&L;&T;&T;&T)`

### CT GET CHART COORDINATES

`CT GET CHART COORDINATES (area; object; left; top; right; bottom)`

Returns the rectangle of a chart's plot area (the region inside the axes) in document coordinates.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `left` | Integer (output) | Left, in points, rounded. |
| `top` | Integer (output) | Top, in points. |
| `right` | Integer (output) | Right, in points. |
| `bottom` | Integer (output) | Bottom, in points. |

- On error, output parameters receive -32000.
- The rectangle is computed by the chart layout, or is the one set with CT SET CHART COORDINATES.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected.

**Thread-safe:** yes. **4D syntax:** `CT GET CHART COORDINATES(&L;&L;&L;&L;&L;&L)`

### CT SET CHART COORDINATES

`CT SET CHART COORDINATES (area; object; left; top; right; bottom)`

Fixes the plot area of a chart to a given rectangle instead of letting the layout compute it.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `object` | Longint | ID of a chart object in the area, or 0 for the first selected chart. |
| `left` | Integer | Left, in document points. |
| `top` | Integer | Top, in document points. |
| `right` | Integer | Right, in document points. |
| `bottom` | Integer | Bottom, in document points. |

- Corners may be given in either order (the rectangle is normalized).
- The rectangle is stored relative to the chart's frame, so it moves with the chart.

**Errors:** [1](errors.md#error-1) area reference is invalid; [12](errors.md#error-12) no object with that ID; [13](errors.md#error-13) the object is not a chart (or, with object 0, the selection holds no chart); [15](errors.md#error-15) object is 0 and nothing is selected; [50](errors.md#error-50) the rectangle is less than 4 points wide or high.

**Thread-safe:** yes. **4D syntax:** `CT SET CHART COORDINATES(&L;&L;&L;&L;&L;&L)`
<!-- END reference -->
