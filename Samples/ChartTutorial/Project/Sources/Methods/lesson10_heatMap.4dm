//%attributes = {}
// A heat map from ORDA: months by regions, coloured by amount.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chartFromEntities("heat map"; ds.Sales.all().orderBy("month"); "monthName"; "amount"; "region").frame(20; 20; 540; 400) \
.options({colorScale: "sequential"; cellValues: True})
return "Heat map: the darker the cell, the higher the sales."
