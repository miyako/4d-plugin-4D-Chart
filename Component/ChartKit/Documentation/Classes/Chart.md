# cs.Chart.Chart

A chart of an area, returned by `cs.Chart.Area.chart()` and `chartFromEntities()`. Setters
return the chart, so calls chain; failures go to the area's `.errors`.

```4d
$area.chart("column"; $data).options({palette: "colorblind"; cornerRadius: 6}).legend(True; "bottom").title("values"; "Sales")
```

| Member | Description |
|---|---|
| `.area`, `.id` | Its area and object ID. |
| `.kind` | The type code. |
| `.type(type)` | Changes the type (code or name); options return to that type's defaults. |
| `.options(object)` | Options by name, others kept: `horizontal`, `stacking` (`"none"`, `"stacked"`, `"proportional"`), `overlap`, `gap`, `points`, `startAngle`, and for every type `palette` (`"default"`, `"classic"`, `"colorblind"`, `"greys"`, `"pastel"`), `logarithmic`, `lineShape` (`"straight"`, `"smooth"`, `"step"`), `markers`, `trend` (`"none"`, `"linear"`, `"average"`), `averagePeriod`, `donutHole`, `cornerRadius`, `leaderLines`, `secondAxis` and `asLines` (collections of series numbers), and for 3D charts `lighting` (faces shaded by their angle to a light), `perspective`, `shape` (`"box"`, `"cylinder"`, `"cone"`, `"pyramid"`), `surfaceColors` (`"shades"`, `"bands"`), `smoothing` (0-3), `contours`, `floorMap`, `colorScale` and `shadow` (Booleans). Any element by number: `{element21: 1}`. The extension types' own options: bubble `bubbleSize` (1–100), `negativeSizes` (`"hidden"`, `"hollow"`); waterfall `horizontal`, `total`, `gap`; stock `stockStyle` (`"candlestick"`, `"ohlc"`, `"highLow"`); histogram `bins` (0 automatic), `cumulative`, `binsAs` (`"counts"`, `"percent"`); box plot `whiskers` (`"minMax"`, `"iqr"`), `outliers`, `mean`; heat map `colorScale` (`"sequential"`, `"diverging"`; on 3D surfaces `colorScale` is their Boolean option), `cellValues`. See the plugin's chart-extensions document. |
| `.legend(show; location)` | `"topLeft"`, `"bottomLeft"`, `"topRight"`, `"bottomRight"`, `"left"`, `"right"`, `"top"`, `"bottom"`. |
| `.title(axis; text)` | `"category"`, `"series"` or `"values"`; `""` removes it. |
| `.values(position; format)` | Value labels: `"none"`, `"outsideTop"`, `"outsideBottom"`, `"insideTop"`, `"insideMiddle"`, `"insideBottom"`, `"axis"`. |
| `.scale(minimum; maximum; step)` | The values axis; `Null` for automatic. |
| `.color(series; color)` | A series' colour (series from 1); `"#RRGGBB"`, `{red; green; blue}` or a colour value. |
| `.font(part; font; size; style; color)` | `"labels"`, `"titles"` or `"legend"`; empty or `Null` arguments are left as they are. |
| `.view(rotation; elevation)` | 3D charts: rotation in degrees, any value taken modulo 360 (-30 is 330); elevation 0-90. |
| `.frame(left; top; width; height)` | Position and size in points. |
| `.update()` | Rebuilds a chart made from records from the current selection. |
