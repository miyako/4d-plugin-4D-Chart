//%attributes = {"invisible":true}
// Compiles the project (the compiler rejects non-thread-safe commands in preemptive methods),
// then runs test_preemptive in a second tool4d opened in compiled mode.
var $status : Object
var $entry : Object
var $errors; $output : Text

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

$output:=tool4d_run("test_preemptive"; "--dataless --opening-mode=compiled")
If (Position("PASS"; $output)=0)
	LOG EVENT(Into system standard outputs; "compiled run:"+Char(Line feed)+$output+Char(Line feed); Error message)
End if 
ASSERT(Position("PASS"; $output)>0)
