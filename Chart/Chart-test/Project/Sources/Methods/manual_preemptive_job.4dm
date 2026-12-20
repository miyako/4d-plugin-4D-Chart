//%attributes = {"invisible":true,"preemptive":"capable"}
// Manual sample (docs/manual/06-export-printing.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
// A method with the "Can be run in preemptive processes" property
#DECLARE($values : Collection) : Picture
var $area; $chart; $i : Integer
var $picture : Picture
ARRAY TEXT($categories; $values.length)
ARRAY TEXT($series; 1)
ARRAY REAL($data; $values.length)
For ($i; 1; $values.length)
	$categories{$i}:=String($i)
	$data{$i}:=$values[$i-1]
End for 
$series{1}:="Load"
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 4; 1; $categories; $series; $data)
$picture:=CT Area to picture($area; -1)  // PNG, thread-safe
CT DELETE OFFSCREEN AREA($area)
return $picture
// manual:end
