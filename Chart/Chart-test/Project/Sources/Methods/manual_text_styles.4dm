//%attributes = {"invisible":true}
// Manual sample (docs/manual/03-editor.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
var $area; $text; $font; $size; $style; $color; $justification : Integer
$area:=CT New offscreen area
$text:=CT Draw text($area; 20; 20; 400; 60; "Sales rose 12% in Q4")
CT SET TEXT ATTRIBUTES($area; $text; -1; 16; 0; -1; -1)  // the whole object: 16 points, plain
CT GET TEXT ATTRIBUTES($area; $text; $font; $size; $style; $color; $justification)
// manual:end
ASSERT(CT Error=0)
ASSERT($size=16)
CT DELETE OFFSCREEN AREA($area)
