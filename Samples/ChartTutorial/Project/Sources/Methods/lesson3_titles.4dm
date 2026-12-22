//%attributes = {}
// Axis titles and the legend. A text object above the chart gives it a heading.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()).frame(20; 50; 540; 380) \
.title("category"; "Quarter") \
.title("values"; "Sales (k€)") \
.legend(True; "right")
$area.text("Sales by region, 2026"; 20; 10; 560; 40).font("Helvetica"; 20; ["bold"]; "#1F3A5F")
return "Titles: \"category\", \"values\" (and \"series\" on 3D charts). Legend: 8 locations."
