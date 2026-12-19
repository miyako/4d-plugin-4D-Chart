//%attributes = {"invisible":true}
// Compiles the project (the compiler rejects non-thread-safe commands in preemptive methods),
// then runs test_preemptive in a second tool4d opened in compiled mode.
var $status : Object
var $entry : Object
var $errors; $exe; $command; $output : Text
var $app : 4D.Folder
var $project : 4D.File
var $worker : 4D.SystemWorker

$status:=Compile project
For each ($entry; $status.errors)
	If ($entry.isError)
		$errors:=$errors+String($entry.code.path)+":"+String($entry.lineInFile)+" "+$entry.message+Char(Line feed)
	End if 
End for each 
If (Not($status.success))
	LOG EVENT(Into system standard outputs; "compile errors:"+Char(Line feed)+$errors; Error message)
End if 
ASSERT($status.success)

If (Is macOS)
	$app:=Folder(Application file; fk platform path)
	$exe:=$app.folder("Contents").folder("MacOS").file($app.name).path
Else 
	$exe:=File(Application file; fk platform path).platformPath
End if 
$command:="\""+$exe+"\" --dataless --opening-mode=compiled --startup-method=test_preemptive"
$project:=File(Structure file; fk platform path)
$command:=$command+" \"--project="+(Is macOS ? $project.path : $project.platformPath)+"\""
$worker:=4D.SystemWorker.new($command)
$worker.wait(300)
$output:=String($worker.response)
If (Position("PASS"; $output)=0)
	LOG EVENT(Into system standard outputs; "compiled run:"+Char(Line feed)+$output+String($worker.responseError)+Char(Line feed); Error message)
End if 
ASSERT(Position("PASS"; $output)>0)
