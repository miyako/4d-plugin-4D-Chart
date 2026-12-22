//%attributes = {"invisible":true}
// Real 4D only: a form in a process of its own (not the main one). Its area opens a dialog
// panel, and prints to a file through the system print operation. Writes
// process_form_result.json to the Logs folder, then quits.
// Run: 4D --project <Chart.4DProject> --dataless --user-param process_form_test
#DECLARE($inProcess : Boolean)
var processArea : Integer  // the process_form plugin area variable
var $process; $window : Integer
var $form : Object
If (Not($inProcess))
	$process:=New process(Current method name; 0; "process_form_test"; True)
Else 
	$form:=New object("out"; Get 4D folder(Logs folder); "process"; Current process; "step"; 0)
	$window:=Open form window("process_form"; Plain form window)
	DIALOG("process_form"; $form)
	CLOSE WINDOW($window)
	$form.pass:=($form.process#1) & ($form.panelError=0) & ($form.printError=0) & ($form.pdf)
	TEXT TO DOCUMENT($form.out+"process_form_result.json"; JSON Stringify($form; *))
	QUIT 4D
End if 
