//%attributes = {}
// Columns compare values across categories.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()).legend(True; "bottom")
return "Column: one column per series in each category."
