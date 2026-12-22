//%attributes = {}
// Any query: the North region's sales, by product.
#DECLARE($area : cs.Chart.Area) : Text
var $north : cs.SalesSelection
$north:=ds.Sales.query("region = :1"; "North")

$area.clear()
$area.chartFromEntities("pie"; $north; "product"; "amount").frame(20; 20; 540; 400) \
.values("outsideTop"; "###,##0").legend(True; "right")
return "North: "+String($north.length)+" sales by product."
