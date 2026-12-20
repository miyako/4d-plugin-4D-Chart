//%attributes = {"invisible":true}
// Manual sample (docs/manual/05-data.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
var $area; $text : Integer
ALL RECORDS([Sales])
FIRST RECORD([Sales])
$area:=CT New offscreen area
$text:=CT Draw text($area; 20; 20; 400; 50; "Region: ")
CT INSERT FIELD($area; $text; 8; 8; Table(->[Sales]); Field(->[Sales]region); "")  // at character 8
CT INSERT EXPRESSION($area; $text; 100; 100; "Current date"; "")  // past the end: appended
CT DO COMMAND($area; 6006)  // show the values instead of «[Sales]region» and «Current date»
// manual:end
ASSERT(CT Error=0)
CT DELETE OFFSCREEN AREA($area)
