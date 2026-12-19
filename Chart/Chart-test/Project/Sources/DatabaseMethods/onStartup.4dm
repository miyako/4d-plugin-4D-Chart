var $param : Text
var $value : Real
$value:=Get database parameter(User param value; $param)
If ($param="form_test") | ($param="form_test_hold") | ($param="form_test_ime")
	form_test
	QUIT 4D
End if 
