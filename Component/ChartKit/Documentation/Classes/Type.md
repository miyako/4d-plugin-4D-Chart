# cs.Chart.Type

Chart type codes, as a shared singleton: `cs.Chart.Type.me.column`.

`area` 1, `column` 2, `picture` 3, `line` 4, `scatter` 5, `pie` 6, `polar` 7, `xy` 8,
`column3D` 100, `line3D` 101, `area3D` 102, `surface3D` 103, `triangle3D` 104, `spike3D` 105.

`.code(type)` returns the code of a code or a name (`"column"`, `"3D line"`, `"line3D"`, `"XY"`;
0 when unknown).
