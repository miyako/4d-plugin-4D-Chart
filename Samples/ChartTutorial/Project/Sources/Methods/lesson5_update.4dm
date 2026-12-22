//%attributes = {}
// When the data changes, make the chart again from a new selection.
// Here December's West sales grow by 50% each time.
#DECLARE($area : cs.Chart.Area) : Text
var $sale : cs.SalesEntity
For each ($sale; ds.Sales.query("region = :1 and month = :2"; "West"; 12))
	$sale.amount:=Round($sale.amount*1.5; 0)
	$sale.save()
End for each 

$area.clear()
$area.chartFromEntities("column"; ds.Sales.all(); "region"; "amount").frame(20; 20; 540; 400) \
.values("outsideTop"; "###,##0")
return "West now totals "+String(ds.Sales.query("region = :1"; "West").sum("amount"))+". Run \"Reset data\" to start again."
