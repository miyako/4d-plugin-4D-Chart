//%attributes = {"invisible":true}
// Real 4D only (tool4d has no print settings). Run with CT_PAGESETUP_SELFTEST=1 in the
// environment: File > Page Setup then takes 4D's current page setup without showing the dialog.
// 4D --project <Chart.4DProject> --dataless --user-param page_setup_test
// Writes page_setup_result.json, page_setup.json and page_setup.pdf to the Logs folder.
var $result; $page : Object
var $area; $chart; $error; $destination; $check; $orientation : Integer
var $width; $height; $width2; $height2; $width3; $height3 : Real
var $pdf; $previous; $checkPath : Text
$result:=New object("out"; Get 4D folder(Logs folder))
$area:=CT New offscreen area
ARRAY TEXT($cat; 2)
ARRAY TEXT($ser; 1)
ARRAY REAL($val; 2)
$cat{1}:="A"
$cat{2}:="B"
$ser{1}:="Page"
$val{1}:=2
$val{2}:=3
$chart:=CT Chart arrays($area; 2; 1; $cat; $ser; $val)
CT GET DOCUMENT SIZE($area; $width; $height)
$result.before:=[$width; $height]
// As if landscape had been chosen in the dialog.
GET PRINT OPTION(Orientation option; $orientation)
SET PRINT OPTION(Orientation option; 2)
CT DO COMMAND($area; 1008)
$error:=CT Error
$result.error:=$error
SET PRINT OPTION(Orientation option; $orientation)
CT GET DOCUMENT SIZE($area; $width2; $height2)
$result.after:=[$width2; $height2]
CT SAVE DOCUMENT($area; $result.out+"page_setup.json"; ""; 0)
$page:=JSON Parse(Document to text($result.out+"page_setup.json"; "UTF-8"))
$result.page:=$page.settings.page
// Printed on that paper: the PDF page is the whole sheet (checked by the caller).
$pdf:=$result.out+"page_setup.pdf"
If (Test path name($pdf)=Is a document)
	DELETE DOCUMENT($pdf)
End if 
GET PRINT OPTION(Destination option; $destination; $previous)
SET PRINT OPTION(Destination option; 3; $pdf)
GET PRINT OPTION(Destination option; $check; $checkPath)
If ($check=3)
	CT PRINT($area; 0; 0)
	$error:=CT Error
	$result.printError:=$error
End if 
SET PRINT OPTION(Destination option; $destination; $previous)
$result.pdfExists:=(Test path name($pdf)=Is a document)
// Undo brings the previous size back.
CT DO COMMAND($area; 2001)
CT GET DOCUMENT SIZE($area; $width3; $height3)
$result.afterUndo:=[$width3; $height3]
CT DELETE OFFSCREEN AREA($area)
$result.pass:=($result.error=0) & ($result.page#Null) & ($result.printError=0) & $result.pdfExists & ($width3=$width) & ($height3=$height)
If ($result.page#Null)
	$result.pass:=$result.pass & ($result.page.orientation=2) & ($result.page.paperWidth>$result.page.paperHeight)\
	 & (Abs($width2-($result.page.paperWidth-$result.page.margins[0]-$result.page.margins[2]))<0.01)\
	 & (Abs($height2-($result.page.paperHeight-$result.page.margins[1]-$result.page.margins[3]))<0.01)
End if 
TEXT TO DOCUMENT($result.out+"page_setup_result.json"; JSON Stringify($result; *))
