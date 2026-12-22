//%attributes = {}
// A chart from an ORDA entity selection: one column per region, its amounts summed.
#DECLARE($area : cs.Chart.Area) : Text
var $sales : cs.SalesSelection
$sales:=ds.Sales.all()

$area.clear()
$area.chartFromEntities("column"; $sales; "region"; "amount").frame(20; 20; 540; 400) \
.title("values"; "Sales").values("outsideTop"; "###,##0")
return String($sales.length)+" sales, "+String($sales.sum("amount"))+" in all."
