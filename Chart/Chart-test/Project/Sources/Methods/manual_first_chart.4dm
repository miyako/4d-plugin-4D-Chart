//%attributes = {"invisible":true}
// Manual sample (docs/manual/01-getting-started.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart : Integer
ARRAY TEXT($quarters; 4)
ARRAY TEXT($regions; 2)
ARRAY REAL($units; 8)  // 4 quarters x 2 regions, one region after the other
$quarters{1}:="Q1"
$quarters{2}:="Q2"
$quarters{3}:="Q3"
$quarters{4}:="Q4"
$regions{1}:="North"
$regions{2}:="South"
$units{1}:=120  // North, Q1 to Q4
$units{2}:=150
$units{3}:=140
$units{4}:=180
$units{5}:=90  // South, Q1 to Q4
$units{6}:=110
$units{7}:=130
$units{8}:=120

$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $quarters; $regions; $units)  // 2: column chart
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Units sold")  // values axis title, left, rotated
CT SAVE DOCUMENT($area; $folder.file("first-chart.png").platformPath; "PNG"; -1)
ASSERT(CT Error=0)  // manual:hide
CT DELETE OFFSCREEN AREA($area)
// manual:end
