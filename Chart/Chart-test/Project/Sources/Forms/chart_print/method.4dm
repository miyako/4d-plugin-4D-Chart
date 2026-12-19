// Printed by print_form_test: 4D gives the printed form a new %Chart area, filled here.
var $area; $chart; $error : Integer
Case of
	: (Form event code=On Printing Detail)
		$area:=OBJECT Get pointer(Object named; "printArea")->
		ARRAY TEXT($cat; 3)
		ARRAY TEXT($ser; 1)
		ARRAY REAL($val; 3)
		$cat{1}:="A"
		$cat{2}:="B"
		$cat{3}:="C"
		$ser{1}:="Printed"
		$val{1}:=3
		$val{2}:=1
		$val{3}:=2
		$chart:=CT Chart arrays($area; 2; 1; $cat; $ser; $val)
		Form.area:=$area
		Form.chart:=$chart
		$error:=CT Error
		Form.error:=$error
End case 
