//%attributes = {"invisible":true}
// Manual sample (docs/manual/05-data.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $text : Integer
var $destination : Integer
var $previous : Text
$area:=CT New offscreen area
$text:=CT Draw text($area; 40; 40; 400; 70; "Region: ")
CT INSERT FIELD($area; $text; 8; 8; Table(->[Sales]); Field(->[Sales]region); "")
ALL RECORDS([Sales])
GET PRINT OPTION(Destination option; $destination; $previous)
SET PRINT OPTION(Destination option; 3; $folder.file("merge.pdf").platformPath)  // a PDF file (macOS)
CT PRINT MERGE($area; Table(->[Sales]); 0; 0)  // one page per record
SET PRINT OPTION(Destination option; $destination; $previous)
CT DELETE OFFSCREEN AREA($area)
// manual:end
If (Is macOS)
	ASSERT(CT Error=0)
	ASSERT($folder.file("merge.pdf").exists)
End if 
