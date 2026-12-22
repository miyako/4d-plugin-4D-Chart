//%attributes = {}
// Lines show a trend; lineShape is "straight", "smooth" or "step".
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("line"; sample_quarters()).options({lineShape: "smooth"; markers: "circle"}).legend(True; "bottom")
return "Line: smooth lines with markers."
