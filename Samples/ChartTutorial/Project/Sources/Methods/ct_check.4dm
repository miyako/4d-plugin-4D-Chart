//%attributes = {}
// After a CT command: adds its error, if any, to the ChartKit area's .errors.
#DECLARE($area : cs.Chart.Area; $command : Text) : Boolean
var $code : Integer
var $message : Text
$code:=CT Error($message)
If ($code#0)
	$area.errors.push({code: $code; message: $message; command: $command})
End if 
return $code=0
