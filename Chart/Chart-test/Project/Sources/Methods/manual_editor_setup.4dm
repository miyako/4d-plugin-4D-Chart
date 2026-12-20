//%attributes = {"invisible":true}
// Manual sample (docs/manual/03-editor.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
var chartArea : Integer  // manual:hide
chartArea:=CT New offscreen area  // manual:hide
// manual:begin
// On Load: a lighter editor for end users
CT SET DISPLAY(chartArea; 3; 0)  // hide the object tools
CT SET DISPLAY(chartArea; 9; 1)  // show the rulers
CT SET AREA PROPERTY(chartArea; 100; 2)  // the interface in Japanese
CT SET PROPERTIES(chartArea; 0; 0; -1; 1)  // no alert before a chart type change
CT EXPERT MODE(chartArea; 1)
CT EXPERT COMMAND(chartArea; 1006; 1)  // disable File > Save as Template
CT SET ENTERABLE(chartArea; 1; 1)  // enterable, never shown as a button
// manual:end
ASSERT(CT Error=0)
var $checked; $available : Integer
var $name : Text
CT MENU STATUS(chartArea; $checked; 1006; $available; $name)
ASSERT($available=0)
CT DELETE OFFSCREEN AREA(chartArea)
