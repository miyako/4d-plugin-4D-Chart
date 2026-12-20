//%attributes = {"invisible":true}
// Manual sample (docs/manual/05-data.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
var $area; $chart : Integer
ARRAY LONGINT($valueFields; 1)
$valueFields{1}:=Field(->[Sales]amount)  // one series per values field
ALL RECORDS([Sales])
ORDER BY([Sales]; [Sales]region; >)
$area:=CT New offscreen area
// one category per distinct region (groupCategory 1), amounts summed
$chart:=CT Chart selection($area; 2; 1; 1; Table(->[Sales]); Field(->[Sales]region); $valueFields)
// manual:end
ASSERT(CT Error=0)
ASSERT($chart>0)
ASSERT(CT Get legend text($area; $chart; 1)="amount")
CT DELETE OFFSCREEN AREA($area)
