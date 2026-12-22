//%attributes = {}
// Opens a document saved by "Save .4dct": it replaces what the area shows.
#DECLARE($area : cs.Chart.Area) : Text
var $file : 4D.File
$file:=tutorial_output().file("sales.4dct")
If (Not($file.exists))
	lesson7_save($area)
End if 

$area.clear()
$area.open($file)
return "Opened "+$file.fullName+": "+String($area.count())+" objects."
