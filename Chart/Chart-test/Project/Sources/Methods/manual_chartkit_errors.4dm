//%attributes = {"invisible":true}
// Manual sample (docs/manual/07-chartkit.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
var $area : cs.Chart.Area
var $error : Object
$area:=cs.Chart.Area.new()
$area.chart("column"; {categories: []; series: []})  // no categories: CT Chart arrays fails
$area.size(9000; 9000)  // too large: CT SET DOCUMENT SIZE fails
For each ($error; $area.errors)
	// $error.command, $error.code, $error.message
End for each 
$area.errors:=[]  // start again; $area.ok is True
$area.close()
// manual:end
ASSERT($area.ref=0)
