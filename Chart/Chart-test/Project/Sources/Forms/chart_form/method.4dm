// Interactive area check driven by form_test (real 4D only; tool4d has no forms).
var $area; $chart : Integer
var $l; $t; $r; $b : Real
var $picture : Picture
var $x; $y; $ol; $ot; $or; $ob; $error : Integer

Case of
	: (Form event code=On Load)
		Form.step:=0
		SET TIMER(10)
		
	: (Form event code=On Timer)
		Form.step:=Form.step+1
		$area:=OBJECT Get pointer(Object named; "chartArea")->
		Case of
			: (Form.step=1)
				Form.area:=$area
				ARRAY TEXT($cat; 4)
				ARRAY TEXT($ser; 2)
				ARRAY REAL($val; 8)
				$cat{1}:="Q1"
				$cat{2}:="Q2"
				$cat{3}:="Q3"
				$cat{4}:="Q4"
				$ser{1}:="東京"
				$ser{2}:="Paris"
				For ($x; 1; 8)
					$val{$x}:=($x*37)%11+2
				End for 
				$chart:=CT Chart arrays($area; 4; 1; $cat; $ser; $val)
				Form.chart:=$chart
				$error:=CT Error
				Form.error:=$error
				CT EVENT FILTER($area; -1)
				CT ON EVENT("form_on_event")
				CT SELECT($area; -1; 0)
				
			: (Form.step=3)
				FORM SCREENSHOT($picture)
				WRITE PICTURE FILE(Form.out+"form_1_chart.png"; $picture; ".png")
				CT GET BOUNDARY($area; Form.chart; $l; $t; $r; $b)
				Form.chartBounds:=[$l; $t; $r; $b]
				OBJECT GET COORDINATES(*; "chartArea"; $ol; $ot; $or; $ob)
				Form.areaRect:=[$ol; $ot; $or; $ob]
				Form.selectedBefore:=CT Count($area; 0)
				$x:=$ol+Int(($l+$r)/2)
				$y:=$ot+Int(($t+$b)/2)
				Form.click:=[$x; $y]
				POST CLICK($x; $y; Current process)
				
			: (Form.step=6)
				Form.selectedAfter:=CT Count($area; 0)
				Form.lastEvent:=CT Last event($area)
				FORM SCREENSHOT($picture)
				WRITE PICTURE FILE(Form.out+"form_2_selected.png"; $picture; ".png")
				
			: (Form.step>=(6+Num(Form.hold)))
				CANCEL
		End case 
End case 
