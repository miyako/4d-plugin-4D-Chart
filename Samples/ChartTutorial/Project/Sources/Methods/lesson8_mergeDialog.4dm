//%attributes = {}
// Print merge with the print dialog, cancellable.
#DECLARE($area : cs.Chart.Area) : Text
lesson8_letter($area)
CT PRINT MERGE($area.ref; Table(->[Regions]); 1; 1)
return ct_check($area; "CT PRINT MERGE") ? "Print merge done." : "Not printed."
