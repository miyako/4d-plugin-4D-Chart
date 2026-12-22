//%attributes = {}
// Turns "Show Values" on (menu command 6006), or refreshes the values when it is on.
#DECLARE($area : cs.Chart.Area)
var $checked; $available : Integer
var $name : Text
CT MENU STATUS($area.ref; $checked; 6006; $available; $name)
If ($checked=1)  // values shown: switch to references and back, to read the record again
	CT DO COMMAND($area.ref; 6006)
End if 
CT DO COMMAND($area.ref; 6006)
