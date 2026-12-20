//%attributes = {"invisible":true}
// The type and data of a chart, read from the area's native document (for test_migration).
#DECLARE($area : Integer; $chart : Integer) : Object
var $path : Text
var $doc; $object : Object
$path:=Temporary folder+"migration_"+String($area)+".4dct"
CT SAVE DOCUMENT($area; $path; ""; -1)
$doc:=JSON Parse(Document to text($path; "UTF-8"))
DELETE DOCUMENT($path)
$object:=$doc.objects.query("id = :1"; $chart)[0]
return {type: CT Get chart type($area; $chart); data: $object.chart.data}
