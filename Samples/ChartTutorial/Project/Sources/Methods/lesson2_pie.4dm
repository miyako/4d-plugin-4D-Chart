//%attributes = {}
// A pie shows the parts of one whole: here the Q4 sales of each region, as a donut.
#DECLARE($area : cs.Chart.Area) : Text
var $data : Object
var $region : Object
$data:={categories: []; series: [{name: "Q4"; values: []}]}
For each ($region; sample_quarters().series)
	$data.categories.push($region.name)
	$data.series[0].values.push($region.values[3])
End for each 

$area.clear()
$area.chart("pie"; $data).options({donutHole: 45; leaderLines: True}).values("outsideTop"; "###0").legend(True; "right")
return "Pie: one series; each category is a slice. donutHole makes a donut."
