//%attributes = {}
// Fonts of the chart's labels, titles and legend: font, size, style and colour.
// Empty or Null arguments keep what was there.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("line"; sample_quarters()) \
.title("values"; "Sales (k€)").legend(True; "top") \
.font("labels"; "Georgia"; 12; Null; "#555555") \
.font("titles"; "Georgia"; 14; ["bold"; "italic"]; "#1F3A5F") \
.font("legend"; "Georgia"; 13; Null; Null)
return "Fonts by part: \"labels\", \"titles\", \"legend\"."
