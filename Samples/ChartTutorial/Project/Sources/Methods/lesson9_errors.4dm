//%attributes = {}
// Errors. CT commands set CT Error after each call; ChartKit collects every failure in
// .errors ({code; message; command}) and carries on, so a sequence is checked once with .ok.
#DECLARE($area : cs.Chart.Area) : Text
var $code : Integer
var $message; $report : Text
var $error : Object

$area.clear()
CT SET 3D VIEW($area.ref; 9999; 30; 30)  // no object 9999
$code:=CT Error($message)
$report:="CT Error: "+String($code)+" ("+$message+")"

$area.chart("column"; sample_quarters()).view(30; 30)  // view() is for 3D charts
$area.chart("nonsense"; sample_quarters())  // not a chart type
For each ($error; $area.errors)
	$report+=Char(Line feed)+"ChartKit: "+$error.command+" → "+String($error.code)+" ("+$error.message+")"
End for each 
$area.errors.clear()  // handled
return $report
