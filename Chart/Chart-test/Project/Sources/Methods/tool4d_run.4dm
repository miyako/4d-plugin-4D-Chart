//%attributes = {"invisible":true}
// Runs this project in a second tool4d and returns its standard output.
#DECLARE($startup : Text; $options : Text) : Text
var $app : 4D.Folder
var $project : 4D.File
var $exe; $command : Text
var $worker : 4D.SystemWorker
If (Is macOS)
	$app:=Folder(Application file; fk platform path)
	$exe:=$app.folder("Contents").folder("MacOS").file($app.name).path
Else 
	$exe:=File(Application file; fk platform path).platformPath
End if 
$project:=File(Structure file; fk platform path)
$command:="\""+$exe+"\" "+$options+" --startup-method="+$startup
$command:=$command+" \"--project="+(Is macOS ? $project.path : $project.platformPath)+"\""
$worker:=4D.SystemWorker.new($command)
$worker.wait(300)
return String($worker.response)+String($worker.responseError)
