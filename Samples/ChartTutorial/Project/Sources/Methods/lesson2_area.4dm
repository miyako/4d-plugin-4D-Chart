//%attributes = {}
// Stacked areas show how the parts of a total change.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("area"; sample_quarters()).options({stacking: "stacked"}).legend(True; "bottom")
return "Area: stacked."
