//%attributes = {"invisible":true}
// Manual sample (docs/manual/05-data.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart : Integer
ALL RECORDS([Sales])
ORDER BY([Sales]; [Sales]quarter; >; [Sales]region; >)
$area:=CT New offscreen area
// categories: quarters; series: one per region; values: the amounts, summed
$chart:=CT Chart data($area; 4; 1; 1; 1; Table(->[Sales]); Field(->[Sales]quarter); Field(->[Sales]region); Field(->[Sales]amount))
CT SAVE DOCUMENT($area; $folder.file("chart-data.png").platformPath; "PNG"; -1)
// manual:end
ASSERT(CT Error=0)
ASSERT(CT Get legend text($area; $chart; 1)="East")
// New records: CT UPDATE CHART reads the current selection again
CREATE RECORD([Sales])
[Sales]region:="North"
[Sales]quarter:="Q4"
[Sales]amount:=500
SAVE RECORD([Sales])
ALL RECORDS([Sales])
CT UPDATE CHART($area; $chart; 0)
ASSERT(CT Error=0)
CT DELETE OFFSCREEN AREA($area)
