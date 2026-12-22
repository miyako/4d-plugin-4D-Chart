//%attributes = {}
// Two attributes, two series: amounts as columns, units as a line on a second values axis.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chartFromEntities("column"; ds.Sales.query("product = :1"; "Gadgets").orderBy("month"); "monthName"; ["amount"; "units"]).frame(20; 20; 540; 400) \
.options({secondAxis: [2]; asLines: [2]}).legend(True; "bottom")
return "Gadgets: amount (left axis) and units (right axis)."
