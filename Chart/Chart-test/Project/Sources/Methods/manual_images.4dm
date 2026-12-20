//%attributes = {"invisible":true}
// Writes the manual's chart images to docs/manual/images/charts (run by
// tools/render_manual_images.py; not part of test_all).
var $folder : 4D.Folder
var $output; $data : Text
$folder:=Folder(Get 4D folder(Database folder); fk platform path).parent.parent.folder("docs/manual/images/charts")
$folder.create()
manual_first_chart($folder)
manual_objects($folder)
manual_column_options($folder)
manual_axes($folder)
manual_pie($folder)
manual_xy($folder)
manual_3d($folder)
manual_gallery($folder)
manual_chartkit_first($folder)
manual_chartkit_shapes($folder)
manual_chartkit_types($folder)
$data:=Temporary folder+"ct_manual_"+String(Random)+".4DD"
$output:=tool4d_run("manual_records"; "--opening-mode interpreted --create-data \"--data="+(Is macOS ? Convert path system to POSIX($data) : $data)+"\" \"--user-param="+$folder.path+"\"")
If (Position("PASS"; $output)=0)
	LOG EVENT(Into system standard outputs; "manual records run:"+Char(Line feed)+$output+Char(Line feed); Error message)
End if 
LOG EVENT(Into system standard outputs; "PASS"+Char(Line feed); Information message)
