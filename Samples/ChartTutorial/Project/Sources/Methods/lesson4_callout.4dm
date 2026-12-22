//%attributes = {}
// Notes on a chart: a box and an arrow that point at the best quarter.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()).frame(20; 80; 540; 360).legend(True; "bottom")
$area.rectangle(340; 10; 560; 60; 8).fill("#FFF6D5").line("#C9A227"; 1)
$area.text("North: best quarter ever"; 350; 22; 550; 50).font("Helvetica"; 14; ["bold"]; "#6B5300"; "center")
$area.line(450; 60; 470; 110; 2).line("#C9A227"; 2)
return "A chart, a rounded box, a text and an arrow: "+String($area.count())+" objects."
