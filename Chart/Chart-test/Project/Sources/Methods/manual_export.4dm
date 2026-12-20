//%attributes = {"invisible":true}
// Manual sample (docs/manual/06-export-printing.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart; $note : Integer
var $picture : Picture
ARRAY TEXT($categories; 3)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 3)
$categories{1}:="Mon"
$categories{2}:="Tue"
$categories{3}:="Wed"
$series{1}:="Tickets"
$values{1}:=42
$values{2}:=37
$values{3}:=51
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
$note:=CT Draw text($area; 10; 420; 400; 440; "Source: help desk")
CT SAVE DOCUMENT($area; $folder.file("tickets.png").platformPath; "PNG"; -1)  // every object
CT SAVE DOCUMENT($area; $folder.file("tickets.jpg").platformPath; "JPEG"; -1)
CT SAVE DOCUMENT($area; $folder.file("tickets.pdf").platformPath; "PDF"; -1)  // vector
CT SAVE DOCUMENT($area; $folder.file("tickets.svg").platformPath; "SVG"; -1)  // vector
CT SAVE DOCUMENT($area; $folder.file("chart-only.svg").platformPath; "SVG"; $chart)  // one object
CT SELECT($area; $note; 1)
CT SAVE DOCUMENT($area; $folder.file("note.png").platformPath; "PNG"; 0)  // the selected objects
$picture:=CT Area to picture($area; -1)  // a PNG picture, for a picture field or variable
ASSERT(Picture size($picture)>0)  // manual:hide
CT DELETE OFFSCREEN AREA($area)
// manual:end
ASSERT(CT Error=0)
ASSERT($folder.file("tickets.pdf").exists & $folder.file("tickets.svg").exists & $folder.file("note.png").exists)
