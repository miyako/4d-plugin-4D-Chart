//%attributes = {"invisible":true}
// Manual sample (docs/manual/04-chart-types.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart : Integer
ARRAY TEXT($years; 5)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 5)
var $i : Integer
For ($i; 1; 5)
	$years{$i}:=String(2021+$i)
	$values{$i}:=[1250; 1980; 2430; 2210; 3120][$i-1]
End for 
$series{1}:="Orders"
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $years; $series; $values)
CT SET REAL SCALE($area; $chart; 0; 0; 0; 1; 0; 3500; 500; 0)  // 0 to 3500, a tick every 500
CT SHOW GRID LINES($area; $chart; 2; 1; 1)  // values axis, major grid, shown
CT SET LABEL ATTRIBUTES($area; $chart; 2; 2; 0; "###,##0")  // values labels on the left
CT SET VALUE ATTRIBUTES($area; $chart; 1; 1; 0; "###,##0")  // values above the columns
CT SET TITLE ATTRIBUTES($area; $chart; 0; 3; 0; "Year")  // category axis title, below
CT SET LEGEND ATTRIBUTES($area; $chart; 0; -1; -1; -1; -1; 0; 0)  // no legend for one series
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 100; 100; CT RGB to color(0x1F*257; 0x6F*257; 0xB4*257))  // series 1, gradient
CT SAVE DOCUMENT($area; $folder.file("axes.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
// manual:end
ASSERT(CT Error=0)
