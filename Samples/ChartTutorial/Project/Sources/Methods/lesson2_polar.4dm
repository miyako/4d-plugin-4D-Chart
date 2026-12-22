//%attributes = {}
// A polar chart puts each category on a spoke.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("polar"; sample_quarters()).legend(True; "bottom")
return "Polar: one spoke per quarter."
