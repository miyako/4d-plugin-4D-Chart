//%attributes = {"invisible":true}
// Manual sample (docs/manual/02-concepts.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $copy; $chart : Integer
var $picture : Picture
ARRAY TEXT($categories; 2)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 2)
$categories{1}:="Yes"
$categories{2}:="No"
$series{1}:="Votes"
$values{1}:=64
$values{2}:=36
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 6; 1; $categories; $series; $values)  // 6: pie chart
// The native document: a versioned JSON file, reopened with every object editable
CT SAVE DOCUMENT($area; $folder.file("votes.4dct").platformPath; ""; -2)
$copy:=CT New offscreen area
CT OPEN DOCUMENT($copy; $folder.file("votes.4dct").platformPath; 0)
ASSERT(CT Count($copy; -1)=1)  // manual:hide
// A picture: PNG with the document inside, which CT PICTURE TO AREA turns back into objects
$picture:=CT Area to picture($area; -1)
CT NEW DOCUMENT($copy)
CT PICTURE TO AREA($copy; $picture)
ASSERT(CT Get object type($copy; CT Get ID($copy; -1; 1))=CT Get object type($area; $chart))  // manual:hide
CT DELETE OFFSCREEN AREA($copy)
CT DELETE OFFSCREEN AREA($area)
// manual:end
ASSERT(CT Error=0)
