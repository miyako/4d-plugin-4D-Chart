//%attributes = {"invisible":true}
// Manual sample (docs/manual/03-editor.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
var chartArea : Integer  // manual:hide
chartArea:=CT New offscreen area  // manual:hide
// manual:begin
// On Load: send selection changes and double-clicks of the area to a project method
CT EVENT FILTER(chartArea; 1024+2048)  // 1024 selection changed, 2048 double-click
CT ON EVENT("chart_event")  // called with the area, the event and two more parameters
// manual:end
ASSERT(CT Error=0)
CT DELETE OFFSCREEN AREA(chartArea)
