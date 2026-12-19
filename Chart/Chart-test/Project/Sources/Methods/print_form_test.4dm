//%attributes = {"invisible":true}
// Real 4D only (tool4d has no forms): prints chart_print, whose %Chart area is filled in
// On Printing Detail, to a PDF file and writes print_form_result.json to the Logs folder.
// Run: 4D --project <Chart.4DProject> --dataless --user-param print_form_test
var printArea : Integer  // the chart_print plugin area variable
var $form : Object
var $pdf; $previous; $checkPath : Text
var $destination; $check; $height : Integer
$form:=New object("out"; Get 4D folder(Logs folder))
$pdf:=$form.out+"print_form.pdf"
If (Test path name($pdf)=Is a document)
	DELETE DOCUMENT($pdf)
End if 
GET PRINT OPTION(Destination option; $destination; $previous)
SET PRINT OPTION(Destination option; 3; $pdf)
SET PRINT OPTION(Orientation option; 2)  // the 600 pt wide area fits a landscape A4 page
GET PRINT OPTION(Destination option; $check; $checkPath)
$form.destination:=$check
If ($check=3)
	OPEN PRINTING JOB
	$height:=Print form("chart_print"; $form)
	CLOSE PRINTING JOB
End if 
SET PRINT OPTION(Destination option; $destination; $previous)
$form.height:=$height
$form.pdfExists:=(Test path name($pdf)=Is a document)
$form.pdfSize:=$form.pdfExists ? Get document size($pdf) : 0
// An empty page is a few hundred bytes; the chart is drawn as a 300 dpi image.
$form.pass:=($form.error=0) & ($form.chart>0) & ($form.height>0) & ($form.pdfSize>20000)
TEXT TO DOCUMENT($form.out+"print_form_result.json"; JSON Stringify($form; *))
