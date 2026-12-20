//%attributes = {"invisible":true}
// Manual sample (docs/manual/04-chart-types.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart : Integer
ARRAY TEXT($months; 6)
ARRAY TEXT($series; 2)
ARRAY REAL($values; 12)
var $i : Integer
For ($i; 1; 6)
	$months{$i}:=["Jan"; "Feb"; "Mar"; "Apr"; "May"; "Jun"][$i-1]
End for 
$series{1}:="Revenue"
$series{2}:="Margin %"
For ($i; 1; 6)
	$values{$i}:=100+(20*$i)  // revenue
	$values{6+$i}:=18+$i  // margin, in percent
End for 
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $months; $series; $values)
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)  // the type's own options, kept as they are
ARRAY INTEGER($options; 32)
$options{28}:=4  // rounded column corners, 4 points
$options{30}:=2  // series 2 on the second values axis (bit 1)
$options{31}:=2  // and drawn as a line over the columns
$options{24}:=2  // circle markers
$options{32}:=2  // colour-blind safe palette
CT SET CHART OPTIONS($area; $chart; $options)
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Revenue (k€)")
CT SET TITLE ATTRIBUTES($area; $chart; 3; 4; 2; "Margin (%)")  // axis 3: the second values axis
CT SET LEGEND ATTRIBUTES($area; $chart; 1; 0; 0; 0; 8; 0; 0)  // shown, horizontal, at the bottom
CT SAVE DOCUMENT($area; $folder.file("combination.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
// manual:end
ASSERT(CT Error=0)
