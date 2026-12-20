# cs.Chart.Type

Chart type codes, as a shared singleton: `cs.Chart.Type.me.column`.

`area` 1, `column` 2, `picture` 3, `line` 4, `scatter` 5, `pie` 6, `polar` 7, `xy` 8,
`column3D` 100, `line3D` 101, `area3D` 102, `surface3D` 103, `triangle3D` 104, `spike3D` 105.

Extension types (see the plugin's chart-extensions document for their data conventions):
`bubble` 9, `waterfall` 10, `stock` 11, `histogram` 12, `boxPlot` 13, `heatMap` 14.

`.code(type)` returns the code of a code or a name (`"column"`, `"3D line"`, `"line3D"`, `"XY"`, `"box plot"`, `"heat map"`;
0 when unknown).
