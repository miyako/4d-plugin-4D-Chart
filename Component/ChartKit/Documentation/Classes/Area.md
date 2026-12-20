# cs.Chart.Area

A 4D Chart area: the plugin area of a form, or an offscreen area.

```4d
var $area : cs.Chart.Area
$area:=cs.Chart.Area.new()          // offscreen
$area:=cs.Chart.Area.new(Form.chart) // the plugin area variable of a form
```

Each call that fails adds `{code; message; command}` to `.errors` and carries on, so a sequence
of calls can be checked once with `.ok`.

| Member | Description |
|---|---|
| `.ref` | The area reference the plugin's commands take. |
| `.offscreen` | True for an area made by `new()` with no reference. |
| `.errors` / `.ok` | Failed calls; `ok` is true when there are none. |
| `.chart(type; data; size)` → `cs.Chart.Chart` | A chart from collections: `{categories: ["Q1"; "Q2"]; series: [{name: "North"; values: [3; 5]}]}`. `type` is a code or a name (see `cs.Chart.Type`); `size` 1 (default) or 2 the default frame, 3 the document, as `CT Chart arrays`. A `Null` or missing value is drawn as 0. |
| `.chartFromEntities(type; selection; category; values; series)` → `cs.Chart.Chart` | A chart from an ORDA entity selection: one category per distinct value of `category`, values summed; one series per attribute of `values` (a name or a collection), or one per distinct value of `series`. |
| `.text(text; left; top; right; bottom)` → `cs.Chart.Shape` | A text object. |
| `.rectangle(left; top; right; bottom; corner)`, `.oval(…)`, `.line(x1; y1; x2; y2; arrows)` → `cs.Chart.Shape` | Drawn objects; `arrows` 0 none, 1 start, 2 end, 3 both. |
| `.count(scope)` | Objects (-1 all, the default; 0 selected). |
| `.clear()` | Removes every object. |
| `.size(width; height)` | The document size in points (up to 3500). |
| `.display(item; show)` | `"menuBar"`, `"chartTools"`, `"objectTools"`, `"scrollBars"`, `"rulers"`, for an area on a form. |
| `.language(code)` | The interface language: `"en"`, `"ja"`, `"fr"`, `"de"`, `"es"`, or `""` to follow 4D. |
| `.open(file)` | Opens a `.4dct` document, or a PNG or SVG made by the plugin. |
| `.save(file; format; scope)` | Saves `.4dct`, or exports PNG, JPEG, PDF or SVG, by `format` or by the file's extension; `scope` -1 all, 0 selected. |
| `.toBlob(format)` → `4D.Blob` | The document as PNG (default), JPEG, PDF, SVG or 4DCT. |
| `.picture()` → `Picture` | The document as a PNG picture, with the document embedded. |
| `.print(dialog)` | Prints the document. |
| `.close()` | Deletes an offscreen area. |
