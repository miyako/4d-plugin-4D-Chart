//%attributes = {}
// One series per region: the fifth parameter names the attribute that splits the series.
// monthName is a computed attribute (Classes/SalesEntity); orderBy puts the months in order.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chartFromEntities("line"; ds.Sales.all().orderBy("month"); "monthName"; "amount"; "region").frame(20; 20; 540; 400) \
.options({lineShape: "smooth"}).legend(True; "bottom")
return "Monthly sales, one line per region."
