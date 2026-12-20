// template_test: the area starts from the template "templateArea_"; Save as Template rewrites it.
var $area; $oval; $error : Integer
Case of
	: (Form event code=On Load)
		SET TIMER(5)
	: (Form event code=On Timer)
		SET TIMER(0)
		$area:=OBJECT Get pointer(Object named; "templateArea")->
		Form.countLoaded:=CT Count($area; -1)
		$oval:=CT Draw oval($area; 300; 200; 400; 260)
		CT DO COMMAND($area; 1006)  // File > Save as Template
		$error:=CT Error
		Form.saveError:=$error
		CANCEL
End case
