//%attributes = {}
// Bars: a column chart turned on its side with the horizontal option.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()).options({horizontal: True}).legend(True; "bottom")
return "Bars: options({horizontal: True})."
