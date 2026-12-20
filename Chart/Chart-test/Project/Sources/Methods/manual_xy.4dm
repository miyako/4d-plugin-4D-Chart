//%attributes = {"invisible":true}
// Manual sample (docs/manual/04-chart-types.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart; $i : Integer
ARRAY REAL($x; 8)  // numeric categories are the X values
ARRAY TEXT($series; 1)
ARRAY REAL($y; 8)
For ($i; 1; 8)
	$x{$i}:=$i*1.5
	$y{$i}:=[2.1; 3.9; 4.2; 6.8; 7.1; 8.9; 10.4; 11.2][$i-1]
End for 
$series{1}:="Measurements"
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 8; 1; $x; $series; $y)  // 8: XY chart
ARRAY INTEGER($options; 3)
$options{1}:=1  // circles
$options{2}:=0  // no connecting lines
$options{3}:=1  // regression line
CT SET CHART OPTIONS($area; $chart; $options)
CT SET X REAL SCALE($area; $chart; 0; 0; 0; 1; 0; 14; 2; 0)
CT SET TITLE ATTRIBUTES($area; $chart; 0; 3; 0; "Dose (mg)")
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Response")
CT SAVE DOCUMENT($area; $folder.file("xy.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
// manual:end
ASSERT(CT Error=0)
