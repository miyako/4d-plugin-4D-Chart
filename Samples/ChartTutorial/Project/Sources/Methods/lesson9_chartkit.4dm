//%attributes = {}
// The same document with ChartKit: collections in, names instead of codes, chained calls.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()).frame(20; 60; 540; 360) \
.legend(True; "bottom") \
.title("values"; "Sales") \
.color(1; "#1F6FB4")
$area.text("Sales by region"; 20; 15; 560; 45).font("Helvetica"; 20; ["bold"]; "#1F3A5F"; "left")
return "ChartKit: "+String($area.count())+" objects, "+($area.ok ? "no errors." : String($area.errors.length)+" errors.")
