//%attributes = {}
// Prints the document. Here 4D's print destination is a PDF file, so nothing comes out of a
// printer; the "Print…" step prints with the print dialog.
#DECLARE($area : cs.Chart.Area) : Text
var $pdf : 4D.File
var $destination : Integer
var $previous : Text
$pdf:=tutorial_output().file("printed.pdf")

$area.clear()
$area.chart("column"; sample_quarters()).frame(20; 20; 520; 360).legend(True; "bottom")
GET PRINT OPTION(Destination option; $destination; $previous)
SET PRINT OPTION(Destination option; 3; $pdf.platformPath)  // 3: a PDF file
$area.print(False)  // False: no print dialog
SET PRINT OPTION(Destination option; $destination; $previous)
return "Printed to "+$pdf.fullName+" in the Output folder."
