// button_mode_test: a 200 x 60 area is a button titled "Sales"; a click opens the full window.
var $area : Integer
Case of 
	: (Form event code=On Load)
		SET TIMER(180)  // time for a screenshot of the button
	: (Form event code=On Timer)
		$area:=OBJECT Get pointer(Object named; "Sales")->
		If (Not(Bool(Form.clicked)))
			Form.clicked:=True
			Form.countBefore:=CT Count($area; -1)
			SET TIMER(60)
			POST CLICK(130; 50)  // the button's centre, in window coordinates
		Else 
			SET TIMER(0)
			Form.countAfter:=CT Count($area; -1)
			CANCEL
		End if 
End case 
