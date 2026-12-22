//%attributes = {}
// The next [Regions] record: the references show its values.
#DECLARE($area : cs.Chart.Area) : Text
If ($area.count()=0)
	lesson8_letter($area)
End if 
NEXT RECORD([Regions])
If (End selection([Regions]))
	FIRST RECORD([Regions])
End if 
lesson8_showValues($area)
return "Record "+String(Selected record number([Regions]))+" of "+String(Records in selection([Regions]))+": "+[Regions]name+"."
