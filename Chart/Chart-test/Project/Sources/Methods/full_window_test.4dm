//%attributes = {"invisible":true}
// Real 4D only: Go to Full Window (CT DO COMMAND 1012) from an area on a form. Run with
// CT_FULLWINDOW_SELFTEST=1: the full window draws a rectangle into the shared document and closes.
// 4D --project <Chart.4DProject> --dataless --user-param full_window_test
var templateArea : Integer  // the template_form plugin area variable
var $result : Object
var $window : Integer
$result:=New object("out"; Get 4D folder(Logs folder); "fullWindow"; True)
$window:=Open form window("template_form"; Plain form window; 100; 100)
DIALOG("template_form"; $result)
CLOSE WINDOW($window)
$result.pass:=($result.fullWindowError=0) & ($result.countAfter=($result.countBefore+1))
TEXT TO DOCUMENT($result.out+"full_window_result.json"; JSON Stringify($result; *))
