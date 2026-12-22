//%attributes = {}
// A document with references: fields of the current [Regions] record, and an expression.
// Each shows «its name», or its value once "Show Values" (menu command 6006) is on.
#DECLARE($area : cs.Chart.Area) : Text
var $label : Text
var $text : Integer
ALL RECORDS([Regions])
ORDER BY([Regions]; [Regions]ID; >)

$area.clear()
$area.text("Regional sales report"; 20; 15; 560; 45).font("Helvetica"; 22; ["bold"]; "#1F3A5F")
$label:="Region: "
$text:=$area.text($label; 20; 60; 560; 82).font("Helvetica"; 15).id
CT INSERT FIELD($area.ref; $text; Length($label); Length($label); Table(->[Regions]); Field(->[Regions]name); "")
$label:="Manager: "
$text:=$area.text($label; 20; 85; 560; 107).font("Helvetica"; 15).id
CT INSERT FIELD($area.ref; $text; Length($label); Length($label); Table(->[Regions]); Field(->[Regions]manager); "")
$label:="Target: "
$text:=$area.text($label; 20; 110; 560; 132).font("Helvetica"; 15).id
CT INSERT FIELD($area.ref; $text; Length($label); Length($label); Table(->[Regions]); Field(->[Regions]target); "###,##0")
$label:="Sales: "
$text:=$area.text($label; 20; 135; 560; 157).font("Helvetica"; 15).id
CT INSERT EXPRESSION($area.ref; $text; Length($label); Length($label); "region_total"; "###,##0")
$area.chartFromEntities("column"; ds.Sales.all(); "region"; "amount").frame(20; 175; 540; 300).title("values"; "Sales of every region")
lesson8_showValues($area)
return "Record "+String(Selected record number([Regions]))+" of "+String(Records in selection([Regions]))+": "+[Regions]name+"."
