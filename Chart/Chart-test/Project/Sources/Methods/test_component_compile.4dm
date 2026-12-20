//%attributes = {"invisible":true}
// The ChartKit component compiles (every class; Apple silicon and Intel on macOS), with this
// project's plugin.
var $project : 4D.File
var $status : Object
var $entry : Object
var $errors : Text
$project:=Folder(Get 4D folder(Database folder); fk platform path).parent.parent.folder("Component/ChartKit/Project").file("ChartKit.4DProject")
ASSERT($project.exists)
// The compiler needs the plugin's commands: this project's plugin, copied (not committed).
var $plugins; $own : 4D.Folder
var $plugin : 4D.Folder
$plugins:=$project.parent.parent.folder("Plugins")
If ($plugins.exists)
	$plugins.delete(Delete with contents)
End if 
$plugins.create()
$own:=Folder(Get 4D folder(Database folder); fk platform path).folder("Plugins")
For each ($plugin; $own.folders())
	$plugin.copyTo($plugins)
End for each 
$status:=Compile project($project; {targets: Is macOS ? ["x86_64_generic"; "arm64_macOS_lib"] : ["x86_64_generic"]})
For each ($entry; $status.errors)
	$errors:=$errors+String($entry.code.path)+":"+String($entry.lineInFile)+" "+$entry.message+Char(Line feed)
End for each 
If (Not($status.success)) | ($errors#"")
	LOG EVENT(Into system standard outputs; "ChartKit compile:"+Char(Line feed)+$errors; Error message)
End if 
ASSERT($status.success)
