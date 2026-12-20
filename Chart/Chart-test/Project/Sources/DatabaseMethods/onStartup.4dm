var $param : Text
var $value : Real
$value:=Get database parameter(User param value; $param)
If ($param="form_test") | ($param="form_test_hold") | ($param="form_test_ime")
	form_test
	QUIT 4D
End if 
If ($param="print_form_test")
	print_form_test
	QUIT 4D
End if 
If ($param="page_setup_test")
	page_setup_test
	QUIT 4D
End if 
If ($param="template_test")
	template_test
	QUIT 4D
End if 
