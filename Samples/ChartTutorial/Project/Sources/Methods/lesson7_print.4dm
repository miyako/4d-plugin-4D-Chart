//%attributes = {}
// Prints the document with the print dialog.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()).frame(20; 20; 520; 360).legend(True; "bottom")
$area.print(True)
return "Printed."
