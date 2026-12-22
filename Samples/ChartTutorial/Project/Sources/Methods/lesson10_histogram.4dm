//%attributes = {}
// A histogram counts observations: here the amounts of every sale, in 10 ranges.
// The categories are only as many names as there are values.
#DECLARE($area : cs.Chart.Area) : Text
var $amounts : Collection
$amounts:=ds.Sales.all().extract("amount")

$area.clear()
$area.chart("histogram"; {categories: $amounts; series: [{name: "Sales"; values: $amounts}]}) \
.options({bins: 10})
return "Histogram: "+String($amounts.length)+" amounts in 10 bins."
