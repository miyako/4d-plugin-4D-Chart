//%attributes = {"invisible":true}
// Real 4D only (tool4d has no forms): prints chart_print, whose %Chart area is filled in
// On Printing Detail, to a PDF file and writes print_form_result.json to the Logs folder.
// Run: 4D --project <Chart.4DProject> --dataless --user-param print_form_test
var printArea : Integer  // the chart_print plugin area variable
var $form : Object
var $pdf : Text
var $height; $value : Integer
var $print : Object
$form:=New object("out"; Get 4D folder(Logs folder))
$pdf:=$form.out+"print_form.pdf"
If (Test path name($pdf)=Is a document)
	DELETE DOCUMENT($pdf)
End if
// macOS: PDF file destination; Windows: Microsoft Print to PDF with a file destination.
$print:=pdf_destination_set($pdf)
SET PRINT OPTION(Orientation option; 2)  // the 600 pt wide area fits a landscape A4 page
// Windows: 4D's default (Direct2D) printing layer never asks plugin areas to print, so the
// area would be blank. The GDI legacy layer sends eAE_GetPrintSize and eAE_PrintBand.
var $legacy : Integer
If (Is Windows)
	GET PRINT OPTION(Legacy printing layer option; $legacy)
	SET PRINT OPTION(Legacy printing layer option; 1)
End if
GET PRINT OPTION(Legacy printing layer option; $value)
$form.legacyPrintingLayer:=$value
$form.destination:=$print.destinationSet
If ($print.ok)
	OPEN PRINTING JOB
	$height:=Print form("chart_print"; $form)
	CLOSE PRINTING JOB
	pdf_wait($pdf)
End if
pdf_destination_restore($print)
If (Is Windows)
	SET PRINT OPTION(Legacy printing layer option; $legacy)
End if
$form.height:=$height
$form.pdfExists:=(Test path name($pdf)=Is a document)
$form.pdfSize:=$form.pdfExists ? Get document size($pdf) : 0
// An empty page is a few hundred bytes; the chart is drawn as a 300 dpi image.
$form.pass:=($form.error=0) & ($form.chart>0) & ($form.height>0) & ($form.pdfSize>20000)
TEXT TO DOCUMENT($form.out+"print_form_result.json"; JSON Stringify($form; *))
