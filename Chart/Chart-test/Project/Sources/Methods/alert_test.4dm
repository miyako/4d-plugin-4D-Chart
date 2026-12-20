//%attributes = {"invisible":true}
// Real 4D only: the change and save alerts (CT SET PROPERTIES changeAlert, saveAlert) of
// commands chosen in an area, through the chart_alert dialog of the component. Run with
//   CT_ALERT_SELFTEST="12003:save,12005:cancel,1001:cancel,1001:save"
//   CT_SELECTDOC_SELFTEST="<database folder>alerts:alert.4dct" (a system path)
// 1. Line chart: the change alert, Continue.  2. Pie chart: the change alert, Cancel.
// 3. New: the save alert, Cancel.  4. New: the save alert, Save (Save as alert.4dct), then New.
// 4D --project <Chart.4DProject> --dataless --user-param alert_test
// By hand: --user-param alert_click_test with CT_ALERT_SELFTEST="12003:click,12005:click,1001:click,1001:click"
// opens the alerts and waits for a person to click Continue, Cancel, Cancel, Save (within a minute).
#DECLARE($clicks : Boolean)
var Report : Integer  // the alert_form plugin area variable
var $result; $json : Object
var $window : Integer
var $file : 4D.File
$file:=Folder(fk database folder).folder("alerts").file("alert.4dct")
$file.parent.create()
If ($file.exists)
	$file.delete()
End if 
$result:=New object("out"; Get 4D folder(Logs folder); "clicks"; $clicks)
$window:=Open form window("alert_form"; Plain form window; 100; 100)
DIALOG("alert_form"; $result)
CLOSE WINDOW($window)
$result.saved:=$file.exists
If ($result.saved)
	$json:=JSON Parse($file.getText())
	$result.savedCount:=$json.objects.length
	$result.savedType:=$json.objects[0].chart.type
End if 
// The document was saved with its line chart (step 1 applied, step 2 and 3 cancelled), then
// replaced by a new, empty one.
$result.pass:=($result.countBefore=1) & ($result.countAfter=0) & $result.saved & (Num($result.savedType)=4)
File($result.out+Choose($clicks; "alert_click_result.json"; "alert_result.json"); fk platform path).setText(JSON Stringify($result; *))
