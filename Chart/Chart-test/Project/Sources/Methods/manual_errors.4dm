//%attributes = {"invisible":true}
// Manual sample (docs/manual/02-concepts.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
var $area; $code : Integer
var $message : Text
$area:=CT New offscreen area
CT SET DOCUMENT SIZE($area; 5000; 400)  // larger than 3500 points
$code:=CT Error($message)  // 51 and its message; the next command clears it
If ($code#0)
	// handle the error, or log $message
End if 
CT DELETE OFFSCREEN AREA($area)
// manual:end
ASSERT($code=51)
ASSERT($message#"")
