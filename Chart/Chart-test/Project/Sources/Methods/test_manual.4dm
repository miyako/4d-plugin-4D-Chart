//%attributes = {"invisible":true}
// Runs every code sample of the user manual (docs/manual, injected by tools/gen_manual.py).
// Samples that need records run in a second tool4d with a fresh data file (manual_records).
var $output; $data : Text
var $png : Picture
manual_first_chart
manual_form_area
manual_objects
manual_scopes
manual_documents
manual_errors
manual_column_options
manual_axes
manual_pie
manual_xy
manual_3d
manual_chart_part
manual_gallery
manual_export
If (Is macOS)  // the PDF file destination (3) exists on macOS only: never print to a real printer
	manual_print
End if 
$png:=manual_preemptive_job([3; 5; 4; 6; 8; 7])
ASSERT(Picture size($png)>0)
manual_events
manual_editor_setup
manual_menu_status
manual_text_styles
manual_chartkit_first
manual_chartkit_shapes
manual_chartkit_types
manual_chartkit_errors
manual_chartkit_output
$data:=Temporary folder+"ct_manual_"+String(Random)+".4DD"
$output:=tool4d_run("manual_records"; "--opening-mode interpreted --create-data \"--data="+(Is macOS ? Convert path system to POSIX($data) : $data)+"\"")
If (Position("PASS"; $output)=0)
	LOG EVENT(Into system standard outputs; "manual records run:"+Char(Line feed)+$output+Char(Line feed); Error message)
End if 
ASSERT(Position("PASS"; $output)>0)
