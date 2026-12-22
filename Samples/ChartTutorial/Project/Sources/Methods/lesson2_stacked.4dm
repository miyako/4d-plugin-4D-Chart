//%attributes = {}
// Stacked columns show each category's total and its parts.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()).options({stacking: "stacked"}).legend(True; "bottom")
return "Stacked: options({stacking: \"stacked\"}); \"proportional\" makes every column 100%."
