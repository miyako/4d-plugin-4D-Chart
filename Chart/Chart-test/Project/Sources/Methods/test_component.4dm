//%attributes = {"invisible":true}
// The ChartKit component (cs.Chart), loaded from Component/ChartKit through dependencies.json
// and Chart/environment4d.json.
var $area : cs.Chart.Area
var $chart : cs.Chart.Chart
var $box : cs.Chart.Shape
var $options : Collection
var $png : 4D.Blob
var $file : 4D.File
var $type : Integer

ASSERT(cs.Chart.Type.me.code("3D line")=101)
ASSERT(cs.Chart.Type.me.code("column")=cs.Chart.Type.me.column)
ASSERT(cs.Chart.Style.me.color("#FF0000")=CT RGB to color(65535; 0; 0))
ASSERT(cs.Chart.Style.me.color({red: 31; green: 111; blue: 180})=CT RGB to color(31*257; 111*257; 180*257))
ASSERT(cs.Chart.Style.me.color("#1F6FB4")=0x001F6FB4)
ASSERT(cs.Chart.Style.me.textStyle(["bold"; "italic"])=3)

$area:=cs.Chart.Area.new()
ASSERT($area.offscreen && ($area.ref>0))
$chart:=$area.chart("column"; {categories: ["Q1"; "Q2"; "Q3"]; series: [{name: "North"; values: [3; 5; 4]}; {name: "South"; values: [2; Null; 6]}]})
ASSERT($area.ok)
ASSERT($chart.kind=2)
$chart.options({horizontal: True; gap: 40; palette: "colorblind"; cornerRadius: 6; secondAxis: [2]}) \
.legend(True; "bottom").title("values"; "Sales").values("insideTop"; "###,##0").scale(0; 10; 2).color(1; "#1F6FB4")
ASSERT($area.ok)
ARRAY INTEGER($codes; 0)
CT GET CHART OPTIONS($area.ref; $chart.id; $codes)
ASSERT(($codes{1}=1) & ($codes{4}=40) & ($codes{28}=6) & ($codes{30}=2) & ($codes{32}=2))
// Extension types and their options by name.
ASSERT(cs.Chart.Type.me.code("box plot")=13)
ASSERT(cs.Chart.Type.me.code("Heat map")=cs.Chart.Type.me.heatMap)
$chart.type("histogram").options({bins: 4; cumulative: True; binsAs: "percent"})
ASSERT($area.ok & ($chart.kind=12))
CT GET CHART OPTIONS($area.ref; $chart.id; $codes)
ASSERT(($codes{1}=4) & ($codes{2}=1) & ($codes{3}=1))
$chart.type("box plot").options({whiskers: "minMax"; mean: True})
ASSERT($area.ok)
CT GET CHART OPTIONS($area.ref; $chart.id; $codes)
ASSERT(($codes{1}=0) & ($codes{2}=1) & ($codes{3}=1))
$chart.type("heatmap").options({colorScale: "diverging"; cellValues: True})
ASSERT($area.ok & ($chart.kind=14))
$chart.type("waterfall")  // two series: error 30, the chart stays a heat map
ASSERT(Not($area.ok))
ASSERT($chart.kind=14)
$area.errors.clear()
$chart.type("3D column").view(45; 30)
ASSERT($area.ok & ($chart.kind=100))
var $rotation; $elevation : Real
$chart.view(-30; 20).options({lighting: True})
CT GET 3D VIEW($area.ref; $chart.id; $rotation; $elevation)
ASSERT($area.ok & ($rotation=330) & ($elevation=20))
CT GET CHART OPTIONS($area.ref; $chart.id; $codes)
ASSERT($codes{33}=1)
$chart.options({perspective: True; shape: "cone"; shadow: True})
CT GET CHART OPTIONS($area.ref; $chart.id; $codes)
ASSERT($area.ok & ($codes{33}=1) & ($codes{34}=1) & ($codes{35}=2) & ($codes{39}=1))
$chart.type("3D surface").options({surfaceColors: "bands"; smoothing: 2; contours: True; colorScale: True})
CT GET CHART OPTIONS($area.ref; $chart.id; $codes)
ASSERT($area.ok & ($codes{36}=1) & ($codes{37}=2) & ($codes{38}=5))
$chart.options({contours: False; floorMap: True})
CT GET CHART OPTIONS($area.ref; $chart.id; $codes)
ASSERT($codes{38}=6)

$box:=$area.rectangle(10; 10; 110; 60; 4).fill("#EEF4FB").line("#1F6FB4"; 2)
$area.text("Total"; 20; 20; 100; 40).font("Helvetica"; 14; ["bold"]; "#333333"; "center")
ASSERT($area.ok)
ASSERT($box.bounds.right=110)
ASSERT($area.count()=3)

$png:=$area.toBlob("PNG")
ASSERT(($png#Null) && ($png.size>8))
$file:=Folder(Temporary folder; fk platform path).file("chartkit_test.4dct")
$area.save($file)
ASSERT($area.ok & $file.exists)
$area.clear()
ASSERT($area.count()=0)
$area.open($file)
ASSERT($area.count()=3)
$file.delete()

// Errors are collected, not thrown.
$area.chart(0; {categories: []; series: []})
ASSERT(Not($area.ok))
ASSERT($area.errors[0].command="CT Chart arrays")
ASSERT($area.errors[0].code#0)
$area.close()
ASSERT($area.ref=0)
