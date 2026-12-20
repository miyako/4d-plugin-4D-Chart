//%attributes = {"invisible":true}
// Manual sample (docs/manual/06-export-printing.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart : Integer
var $destination : Integer
var $previous : Text
ARRAY TEXT($categories; 2)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 2)
$categories{1}:="Plan"
$categories{2}:="Actual"
$series{1}:="Budget"
$values{1}:=100
$values{2}:=92
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
GET PRINT OPTION(Destination option; $destination; $previous)
SET PRINT OPTION(Destination option; 3; $folder.file("budget-print.pdf").platformPath)  // a PDF file (macOS)
CT PRINT($area; 0; 0)  // not cancellable, no print dialog
SET PRINT OPTION(Destination option; $destination; $previous)
CT DELETE OFFSCREEN AREA($area)
// manual:end
If (Is macOS)
	ASSERT(CT Error=0)
	ASSERT($folder.file("budget-print.pdf").exists)
End if 
