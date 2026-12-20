//%attributes = {"invisible":true}
// Manual sample (docs/manual/04-chart-types.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart; $i : Integer
var $type : Integer
ARRAY TEXT($categories; 6)
ARRAY TEXT($series; 3)
ARRAY REAL($values; 18)
For ($i; 1; 6)
	$categories{$i}:=String($i*10)
End for 
$series{1}:="North"
$series{2}:="South"
$series{3}:="West"
For ($i; 1; 18)
	$values{$i}:=[12; 15; 14; 18; 16; 20; 9; 11; 13; 12; 15; 14; 6; 8; 11; 14; 13; 17][$i-1]
End for 
$area:=CT New offscreen area
CT SET DOCUMENT SIZE($area; 420; 280)
For each ($type; [1; 2; 3; 4; 5; 6; 7; 8; 100; 101; 102; 103; 104; 105])
	CT SELECT($area; -1; 1)  // manual:hide
	CT DO COMMAND($area; 2006)  // manual:hide
	$chart:=CT Chart arrays($area; $type; 3; $categories; $series; $values)  // 3: the whole document
	CT SAVE DOCUMENT($area; $folder.file("type-"+String($type)+".png").platformPath; "PNG"; $chart)
	ASSERT(CT Error=0)  // manual:hide
	CT SELECT($area; $chart; 1)
	CT DO COMMAND($area; 2006)  // Edit > Clear: delete the chart before the next one
End for each 
CT DELETE OFFSCREEN AREA($area)
// manual:end
