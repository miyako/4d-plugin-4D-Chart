//%attributes = {"invisible":true}
// Real 4D only: button mode. A 200 x 60 area is drawn as a button; a posted click opens the full
// window. Run with CT_FULLWINDOW_SELFTEST=1: the full window draws a rectangle and closes.
// 4D --project <Chart.4DProject> --dataless --user-param button_mode_test
var Sales : Integer  // the button_form plugin area variable
var $result : Object
var $window : Integer
$result:=New object("out"; Get 4D folder(Logs folder))
$window:=Open form window("button_form"; Plain form window; 100; 100)
DIALOG("button_form"; $result)
CLOSE WINDOW($window)
$result.pass:=($result.countAfter=($result.countBefore+1))
TEXT TO DOCUMENT($result.out+"button_mode_result.json"; JSON Stringify($result; *))
