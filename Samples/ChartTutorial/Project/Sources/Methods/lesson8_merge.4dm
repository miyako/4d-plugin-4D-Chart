//%attributes = {}
// Print merge: one page per record of the table's current selection, here to a PDF file.
#DECLARE($area : cs.Chart.Area) : Text
var $pdf : 4D.File
var $destination : Integer
var $previous : Text
$pdf:=tutorial_output().file("merge.pdf")
lesson8_letter($area)

GET PRINT OPTION(Destination option; $destination; $previous)
SET PRINT OPTION(Destination option; 3; $pdf.platformPath)  // 3: a PDF file
CT PRINT MERGE($area.ref; Table(->[Regions]); 0; 0)  // 0: not cancellable, no print dialog
ct_check($area; "CT PRINT MERGE")
SET PRINT OPTION(Destination option; $destination; $previous)
return String(Records in selection([Regions]))+" pages printed to "+$pdf.fullName+" in the Output folder."
