//%attributes = {"invisible":true}
// Manual sample (docs/manual/02-concepts.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $title; $box; $badge; $arrow : Integer
$area:=CT New offscreen area
CT SET DOCUMENT SIZE($area; 400; 200)
$title:=CT Draw text($area; 20; 20; 380; 50; "Objects in a document")
$box:=CT Draw rectangle($area; 20; 70; 180; 170; 10)  // corner radius 10 points
$badge:=CT Draw oval($area; 240; 70; 380; 170)
$arrow:=CT Draw line($area; 185; 120; 235; 120; 2)  // 2: arrowhead at the end
CT SET TEXT ATTRIBUTES($area; $title; CT Font number("Helvetica"); 20; 1; CT RGB to color(0x1F*257; 0x6F*257; 0xB4*257); 1)
CT SET FILL ATTRIBUTES($area; $box; 3; CT RGB to color(0xEE*257; 0xF4*257; 0xFB*257))  // 3: solid
CT SET FILL ATTRIBUTES($area; $badge; 100; CT RGB to color(0x2E*257; 0x9E*257; 0x47*257))  // 100: vertical gradient
CT SET LINE ATTRIBUTES($area; $arrow; 3; CT Index to color(256); 2)  // solid, black, 2 points
ASSERT(CT Count($area; -1)=4)  // manual:hide
ASSERT(CT Get object type($area; $box)=CT Get object type($area; $box))  // manual:hide
CT SAVE DOCUMENT($area; $folder.file("objects.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
// manual:end
ASSERT(CT Error=0)
