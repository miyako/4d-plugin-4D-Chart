//%attributes = {}
// A first chart with ChartKit: categories and series as collections.
#DECLARE($area : cs.Chart.Area) : Text
var $data : Object
$data:={categories: ["Q1"; "Q2"; "Q3"; "Q4"]; series: [\
{name: "North"; values: [120; 135; 150; 170]}; \
{name: "South"; values: [90; 110; 105; 140]}]}

$area.clear()
$area.chart("column"; $data)
return "A column chart: 4 categories, 2 series."
