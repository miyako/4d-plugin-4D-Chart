//%attributes = {"invisible":true}
// Manual sample (docs/manual/05-data.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area : cs.Chart.Area
var $sales : cs.SalesSelection
$sales:=ds.Sales.query("amount > :1"; 0).orderBy("quarter")
$area:=cs.Chart.Area.new()
// categories: quarters; one series per region; amounts summed per quarter and region
$area.chartFromEntities("column"; $sales; "quarter"; "amount"; "region") \
.options({stacking: "stacked"}).legend(True; "bottom").title("values"; "Amount")
$area.save($folder.file("orda.png"))
ASSERT($area.ok)  // manual:hide
$area.close()
// manual:end
