//%attributes = {"invisible":true}
// Manual sample (docs/manual/05-data.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
var $area; $chart : Integer  // manual:hide
ARRAY LONGINT($valueFields; 1)  // manual:hide
$valueFields{1}:=Field(->[Sales]amount)  // manual:hide
ALL RECORDS([Sales])  // manual:hide
$area:=CT New offscreen area  // manual:hide
$chart:=CT Chart selection($area; 2; 1; 1; Table(->[Sales]); Field(->[Sales]region); $valueFields)  // manual:hide
// manual:begin
QUERY([Sales]; [Sales]quarter="Q1")  // a new current selection
CT UPDATE CHART($area; $chart; 0)  // the chart is rebuilt from it
// manual:end
ASSERT(CT Error=0)
CT DELETE OFFSCREEN AREA($area)
