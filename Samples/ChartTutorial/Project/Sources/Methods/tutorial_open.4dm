//%attributes = {}
// Opens the tutorial window. Run it again after closing the window.
// The window runs in the main process (1): in other processes the plugin's panels, full
// window and print merge answer error 4.
#DECLARE($inMain : Boolean)
var $window : Integer
If ($inMain)
	$window:=Open form window("Tutorial"; Plain form window; Horizontally centered; Vertically centered)
	DIALOG("Tutorial")
	CLOSE WINDOW($window)
Else 
	CALL WORKER(1; Current method name; True)
End if 
