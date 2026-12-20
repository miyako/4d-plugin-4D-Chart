//%attributes = {"invisible":true}
// Manual sample (docs/manual/04-chart-types.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart; $i : Integer
ARRAY TEXT($quarters; 4)
ARRAY TEXT($regions; 3)
ARRAY REAL($values; 12)
For ($i; 1; 4)
	$quarters{$i}:="Q"+String($i)
End for 
$regions{1}:="North"
$regions{2}:="South"
$regions{3}:="West"
For ($i; 1; 12)
	$values{$i}:=[12; 15; 14; 18; 9; 11; 13; 12; 6; 8; 11; 14][$i-1]
End for 
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 100; 1; $quarters; $regions; $values)  // 100: 3D column chart
CT SET 3D VIEW($area; $chart; 35; 25)  // rotation and elevation, in degrees (0 to 90)
CT SET CHART FILL ATTRIBUTES($area; $chart; 1; 3; 3; CT Index to color(246))  // part 1, 3: the floor
CT SET LEGEND ATTRIBUTES($area; $chart; 1; -1; -1; -1; 6; 0; 0)  // 3D charts start without a legend
CT SAVE DOCUMENT($area; $folder.file("3d-column.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
// manual:end
ASSERT(CT Error=0)
