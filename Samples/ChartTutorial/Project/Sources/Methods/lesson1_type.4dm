//%attributes = {}
// A chart keeps its data when its type changes: type() takes a name or a code, and the
// options return to the new type's defaults.
#DECLARE($area : cs.Chart.Area) : Text
var $chart : cs.Chart.Chart
$area.clear()
$chart:=$area.chart("column"; {categories: ["Q1"; "Q2"; "Q3"; "Q4"]; series: [\
{name: "North"; values: [120; 135; 150; 170]}; \
{name: "South"; values: [90; 110; 105; 140]}]})
$chart.type("line")
return "Made as a column chart, now a line chart (type "+String($chart.kind)+")."
