//%attributes = {"invisible":true}
// Opens the chart_form dialog in real 4D (tool4d has no forms) and writes form_result.json
// to the Logs folder. Run: 4D --project <Chart.4DProject> --dataless --user-param form_test
var chartArea : Integer  // the chart_form plugin area variable
var $form : Object
var $window : Integer
var $events : 4D.File
$events:=Folder(fk logs folder).file("form_events.txt")
If ($events.exists)
	$events.delete()
End if 
// --user-param form_test_hold keeps the window open ~5 s so the screen can be captured.
var $param : Text
var $value : Real
$value:=Get database parameter(User param value; $param)
// --user-param form_test_ime (with CT_IME_SELFTEST=1 in the environment) checks the native
// text input path: real key events and an input method composition instead of POST KEY.
$form:=New object("out"; Get 4D folder(Logs folder); "hold"; ($param="form_test_hold") ? 30 : 0; "ime"; $param="form_test_ime")
$window:=Open form window("chart_form"; Plain form window; 100; 100)
DIALOG("chart_form"; $form)
CLOSE WINDOW($window)
// setText writes native line endings (CRLF on Windows), so drop the carriage returns.
$form.events:=$events.exists ? Split string(Replace string($events.getText(); "\r"; ""); "\n"; sk ignore empty strings) : []
$form.pass:=($form.error=0) & ($form.panelError=0) & ($form.area>0) & ($form.selectedBefore=0) & ($form.selectedAfter=1) & ($form.events.indexOf("1024")>=0)\
 & ($form.countAfterDelete=0) & ($form.events.indexOf("32")>=0) & ($form.textContent=($form.ime ? "Helloab日本" : "Hello 世界!"))
TEXT TO DOCUMENT($form.out+"form_result.json"; JSON Stringify($form; *))
