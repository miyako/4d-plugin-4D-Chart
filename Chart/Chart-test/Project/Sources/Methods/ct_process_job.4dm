//%attributes = {"invisible":true}
// Run by test_records in a new process and in a worker, both cooperative: print merge and
// references work there as in the main process. $signal.result is "" when all is well.
#DECLARE($signal : 4D.Signal; $pdf : Text)
var $area; $text; $error : Integer
var $failure; $path : Text
var $doc; $print : Object
ALL RECORDS([Sales])
ORDER BY([Sales]; [Sales]ID; >)
GOTO SELECTED RECORD([Sales]; 2)
$area:=CT New offscreen area
$text:=CT Draw text($area; 10; 10; 300; 40; "Region: ")
CT INSERT FIELD($area; $text; 8; 8; Table(->[Sales]); Field(->[Sales]region); "")

// Show Values reads the references again, from this process's record
GOTO SELECTED RECORD([Sales]; 3)
CT DO COMMAND($area; 6006)
$path:=$pdf+".4dct"
CT SAVE DOCUMENT($area; $path; ""; -2)
$doc:=JSON Parse(Document to text($path; "UTF-8"))
DELETE DOCUMENT($path)
If (String($doc.objects[0].references[0].value)#"West")
	$failure+="reference shows "+String($doc.objects[0].references[0].value)+"; "
End if 

$print:=pdf_destination_set($pdf)
If ($print.ok)
	CT PRINT MERGE($area; Table(->[Sales]); 0; 0)
	$error:=CT Error
	If ($error#0)
		$failure+="CT PRINT MERGE error "+String($error)+"; "
	Else 
		If (Is macOS)
			If (Position("/Count 3"; Document to text($pdf; "ISO-8859-1"))=0)
				$failure+="the PDF does not have 3 pages; "
			End if 
		End if 
	End if 
End if 
pdf_destination_restore($print)

// The system print operation runs on the main thread, while the main process waits for this one
If (Is macOS)
	var $destination : Integer
	var $previous : Text
	GET PRINT OPTION(Destination option; $destination; $previous)
	SET PRINT OPTION(Destination option; 2; $pdf+".file.pdf")
	CT PRINT($area; 0; 0)
	$error:=CT Error
	SET PRINT OPTION(Destination option; $destination; $previous)
	If ($error#0) & ($error#59)  // 59: no print system in this runtime (tool4d)
		$failure+="CT PRINT error "+String($error)+"; "
	End if 
End if 
CT DELETE OFFSCREEN AREA($area)
Use ($signal)
	$signal.result:=$failure
	$signal.preemptive:=Process info(Current process).preemptive
End use 
$signal.trigger()
