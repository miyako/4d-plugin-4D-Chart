# ChartKit: classes for the 4D Chart plugin

`ChartKit` is a 4D component whose classes (namespace `cs.Chart`) work with charts as objects:
collections and ORDA entity selections in, named options, chained calls and errors collected in
`.errors`. The plugin's commands stay the documented base underneath.

```4d
var $area : cs.Chart.Area
$area:=cs.Chart.Area.new()
$area.chartFromEntities("column"; ds.Sales.all(); "region"; "amount") \
.options({palette: "colorblind"; cornerRadius: 6}).legend(True; "bottom").title("values"; "Sales")
$area.save(File("/RESOURCES/sales.png"))
If (Not($area.ok))
	// $area.errors: [{code; message; command}]
End if 
$area.close()
```

Classes: [Area](ChartKit/Documentation/Classes/Area.md), [Chart](ChartKit/Documentation/Classes/Chart.md),
[Shape](ChartKit/Documentation/Classes/Shape.md), [Type](ChartKit/Documentation/Classes/Type.md),
[Style](ChartKit/Documentation/Classes/Style.md).

## Using it

The component needs the 4D Chart plugin in the host project. Each release's ZIP and DMG carry
`ChartKit.4dbase` beside `Chart.bundle`, compiled for Apple silicon, Intel and Windows, with the
plugin's version: put it in the host's `Components` folder (a compiled host loads only
compiled components).

## Developing it

The test project `Chart/Chart-test` loads this folder as a dependency
(`Project/Sources/dependencies.json` and `Chart/environment4d.json`), so `test_component` and
the ORDA checks in `test_records` run against the source. `test_component_compile` compiles it
with the test project's plugin, copied into `ChartKit/Plugins` (not committed).
