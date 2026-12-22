//%attributes = {}
// Opens the tutorial window. Run it again after closing the window.
// The window runs in the main process (1), where every build of the plugin allows its panels,
// full window and print merge. Older builds answer error 4 in other processes.
#DECLARE($inMain : Boolean)
var $window : Integer
If ($inMain)
	$window:=Open form window("Tutorial"; Plain form window; Horizontally centered; Vertically centered)
	DIALOG("Tutorial")
	CLOSE WINDOW($window)
Else 
	CALL WORKER(1; Current method name; True)
End if 
