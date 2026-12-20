//%attributes = {"invisible":true}
// Manual sample (docs/manual/03-editor.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
var chartArea : Integer  // manual:hide
chartArea:=CT New offscreen area  // manual:hide
CT SET AREA PROPERTY(chartArea; 100; 1)  // manual:hide
// manual:begin
var $checked; $available : Integer
var $name : Text
CT MENU STATUS(chartArea; $checked; 6006; $available; $name)  // Database > Show Values
// $name is the item's text in the area's language; $available is 1 when it can be chosen
CT DO COMMAND(chartArea; 6006)  // switch the references to their values
// manual:end
ASSERT(CT Error=0)
ASSERT($name="Show Values")
CT MENU STATUS(chartArea; $checked; 6006; $available; $name)
ASSERT($name="Show References")
CT DELETE OFFSCREEN AREA(chartArea)
