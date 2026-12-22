//%attributes = {}
// Go to Full Window (1012): the document in a large window; closing it comes back here.
#DECLARE($area : cs.Chart.Area) : Text
lesson6_editor($area)
CT DO COMMAND($area.ref; 1012)
ct_check($area; "CT DO COMMAND")
return "Back from the full window."
