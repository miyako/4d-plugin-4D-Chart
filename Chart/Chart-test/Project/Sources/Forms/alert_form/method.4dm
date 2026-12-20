// alert_test: a selected column chart; CT_ALERT_SELFTEST chooses commands as from the menu and
// answers their alerts. The result is read after a few seconds.
var $area; $chart : Integer
Case of 
	: (Form event code=On Load)
		$area:=OBJECT Get pointer(Object named; "Report")->
		ARRAY TEXT($categories; 2)
		$categories{1}:="Q1"
		$categories{2}:="Q2"
		ARRAY LONGINT($series; 1)
		$series{1}:=1
		ARRAY REAL($values; 2)
		$values{1}:=3
		$values{2}:=5
		$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
		CT SELECT($area; $chart; 1)
		Form.countBefore:=CT Count($area; -1)
		SET TIMER(Choose(Bool(Form.clicks); 3600; 240))
	: (Form event code=On Timer)
		SET TIMER(0)
		$area:=OBJECT Get pointer(Object named; "Report")->
		Form.countAfter:=CT Count($area; -1)
		CANCEL
End case 
