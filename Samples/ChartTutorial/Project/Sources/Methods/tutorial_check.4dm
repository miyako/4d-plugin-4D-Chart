//%attributes = {}
// Runs every lesson step on an offscreen area and prints PASS, or FAIL and what failed, to
// the standard output. Steps marked "interactive" need a form and a person, so they are
// skipped; steps marked "prints" run when 4D can print to a PDF file. Each chart is also
// exported to Output/check/<method>.png to look at. Run it in tool4d (see README.md):
//   tool4d --startup-method=tutorial_check --create-data --data=<new .4DD> --project=…
var $lesson; $step : Object
var $area : cs.Chart.Area
var $message; $previous; $report : Text
var $failures : Collection
var $destination; $check; $count; $skipped : Integer
var $canPDF : Boolean
var $output; $images : 4D.Folder
var $name : Text

If (Data file="")
	LOG EVENT(Into system standard outputs; "FAIL: tutorial_check needs a data file (--create-data --data=…)"+Char(Line feed); Error message)
	return 
End if 
tutorial_seed(True)
$output:=tutorial_output()
$images:=$output.folder("check")
$images.create()
// Printing steps only run if the print destination can be a PDF file.
GET PRINT OPTION(Destination option; $destination; $previous)
SET PRINT OPTION(Destination option; 3; $output.file("probe.pdf").platformPath)
GET PRINT OPTION(Destination option; $check; $report)
SET PRINT OPTION(Destination option; $destination; $previous)
$canPDF:=($check=3)

$failures:=[]
For each ($lesson; tutorial_lessons())
	For each ($step; $lesson.steps)
		If (Position("#DECLARE($area : cs.Chart.Area)"; tutorial_code($step.method))=0)  // the code panel shows it
			$failures.push({method: $step.method; errors: [{message: "no such lesson method"}]})
		End if 
		If (Bool($step.interactive)) | (Bool($step.prints) & Not($canPDF))
			$skipped+=1
			LOG EVENT(Into system standard outputs; "skip "+$step.method+Char(Line feed); Information message)
		Else 
			$area:=cs.Chart.Area.new()
			$message:=""
			Try
				EXECUTE METHOD($step.method; $message; $area)
			Catch
				$failures.push({method: $step.method; errors: Last errors})
			End try
			If ($area.ok)
				$area.save($images.file($step.method+".png"); "PNG"; -2)  // -2: with the document settings (Show Values)
			End if 
			If (Not($area.ok))
				$failures.push({method: $step.method; errors: $area.errors})
			End if 
			LOG EVENT(Into system standard outputs; ($area.ok ? "ok   " : "FAIL ")+$step.method+": "+$message+Char(Line feed); Information message)
			$area.close()
			$count+=1
		End if 
	End for each 
End for each 

// Every method and form compiles (a syntax check: no compiled code is written).
var $compile : Object
var $entry : Object
$compile:=Compile project({targets: []})
For each ($entry; $compile.errors)
	$failures.push({method: String($entry.code.path)+":"+String($entry.lineInFile); errors: [{message: $entry.message}]; warning: Not($entry.isError)})
End for each 

// The files the lessons write.
For each ($name; ["sales.4dct"; "sales.png"; "sales.svg"; "sales.pdf"].concat($canPDF ? ["printed.pdf"; "merge.pdf"] : []))
	If (Not($output.file($name).exists))
		$failures.push({method: "Output"; errors: [{message: $name+" was not written"}]})
	End if 
End for each 

If ($failures.length=0)
	LOG EVENT(Into system standard outputs; "PASS: "+String($count)+" steps run, "+String($skipped)+" skipped"+Char(Line feed); Information message)
Else 
	LOG EVENT(Into system standard outputs; "FAIL: "+JSON Stringify($failures; *)+Char(Line feed); Error message)
End if 
