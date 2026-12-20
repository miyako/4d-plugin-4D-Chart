//%attributes = {"invisible":true}
// Manual sample (docs/manual/01-getting-started.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
var chartArea : Integer  // manual:hide
chartArea:=CT New offscreen area  // manual:hide
// manual:begin
// The form method of a form with a plug-in area of type "4D Chart" named chartArea
var $area; $chart : Integer
// Form event code=On Load:
$area:=chartArea  // the area's variable holds its reference
ARRAY TEXT($months; 3)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 3)
$months{1}:="Jan"
$months{2}:="Feb"
$months{3}:="Mar"
$series{1}:="Visits"
$values{1}:=320
$values{2}:=410
$values{3}:=380
$chart:=CT Chart arrays($area; 4; 1; $months; $series; $values)  // 4: line chart
CT SET DISPLAY($area; 9; 1)  // show the rulers
// manual:end
ASSERT(CT Error=0)
ASSERT(CT Get display($area; 9)=1)
CT DELETE OFFSCREEN AREA(chartArea)
