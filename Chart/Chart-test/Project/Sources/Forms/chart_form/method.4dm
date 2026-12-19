// Interactive area check driven by form_test (real 4D only; tool4d has no forms).
var $area; $chart : Integer
var $l; $t; $r; $b : Real
var $picture : Picture
var $doc : Object
var $objects : Collection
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
				POST KEY(Backspace; 0; Current process)
				
			: (Form.step=8)
				Form.countAfterDelete:=CT Count($area; -1)
				// A tall text box: the click lands in it whatever the toolbar height is.
				Form.text:=CT Draw text($area; 100; 60; 500; 300; "Hello")
				
			: (Form.step=10)
				CT GET BOUNDARY($area; Form.text; $l; $t; $r; $b)
				OBJECT GET COORDINATES(*; "chartArea"; $ol; $ot; $or; $ob)
				$x:=$ol+Int(($l+$r)/2)
				$y:=$ot+Int(($t+$b)/2)
				POST CLICK($x; $y; Current process)
				POST CLICK($x; $y; Current process)
				
			: (Form.step=12) & (Not(Bool(Form.ime)))
				For each ($x; [Character code(" "); Character code("世"); Character code("界"); Character code("!")])
					POST KEY($x; 0; Current process)
				End for each 
				
			: (Form.step=14)
				// form_test_ime: the plugin's self-test shows a composition at this point
				FORM SCREENSHOT($picture)
				WRITE PICTURE FILE(Form.out+"form_3_text.png"; $picture; ".png")
				If (Not(Bool(Form.ime)))
					POST KEY(Escape; 0; Current process)
				End if 
				
			: (Form.step=(16+(Num(Bool(Form.ime))*6)))
				CT SAVE DOCUMENT($area; Form.out+"form_doc.json"; ""; -1)
				$doc:=JSON Parse(Document to text(Form.out+"form_doc.json"; "UTF-8"))
				$objects:=$doc.objects.query("id = :1"; Form.text)
				Form.textContent:=($objects.length=1) ? String($objects[0].content) : ""
				// A dialog panel opened by code in an area on screen (Other Size, 8010)
				CT SELECT($area; Form.text; 1)
				CT DO COMMAND($area; 8010)
				$error:=CT Error
				Form.panelError:=$error
				
			: (Form.step>=(17+(Num(Bool(Form.ime))*6)+Num(Form.hold)))
				FORM SCREENSHOT($picture)
				WRITE PICTURE FILE(Form.out+"form_4_panel.png"; $picture; ".png")
				CANCEL
		End case 
End case 
