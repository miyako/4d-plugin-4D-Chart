//%attributes = {}
// Both together: .ref is the area number and .id the object ID that the CT commands take,
// so any command can finish what ChartKit started. Here: a slice pulled out of a pie.
#DECLARE($area : cs.Chart.Area) : Text
var $chart : cs.Chart.Chart
$area.clear()
$chart:=$area.chart("pie"; {categories: ["North"; "South"; "East"; "West"]; series: [{name: "Q4"; values: [170; 140; 90; 95]}]})
$chart.values("outsideTop"; "###0").legend(True; "right")
CT EXPLODE PIE($area.ref; $chart.id; 1; 20)  // category 1 (North), 20%
return "ChartKit made the pie; CT EXPLODE PIE pulled North out by 20%."
