// Screenshots of the interactive area for docs/migration (real 4D only, run by migration_shots).
// No posted clicks or keys: the chart is built and the panels opened by code.
var $area; $error : Integer
var $picture : Picture
var $kit : cs.Chart.Area
var $chart : cs.Chart.Chart

Case of
	: (Form event code=On Load)
		Form.step:=0
		SET TIMER(15)
		
	: (Form event code=On Timer)
		Form.step:=Form.step+1
		$area:=OBJECT Get pointer(Object named; "chartArea")->
		Case of
			: (Form.step=1)
				$kit:=cs.Chart.Area.new($area)  // an area on a form: pass its variable
				$kit.language("en")
				$chart:=$kit.chart("column"; {categories: ["Q1"; "Q2"; "Q3"; "Q4"]; \
					series: [{name: "North"; values: [120; 135; 150; 170]}; {name: "South"; values: [90; 110; 95; 130]}]})
				$chart.frame(40; 30; 560; 330).legend(True; "bottom").title("values"; "Sales")
				$kit.display("rulers"; True)
				Form.chart:=$chart.id
				Form.errors:=$kit.errors
				CT SELECT($area; $chart.id; 1)
				
			: (Form.step=4)
				FORM SCREENSHOT($picture)
				WRITE PICTURE FILE(Form.out+"editor.png"; $picture; ".png")
				CT DO COMMAND($area; 4010)  // Chart > Options
				$error:=CT Error
				Form.optionsError:=$error
				
			: (Form.step=7)
				FORM SCREENSHOT($picture)
				WRITE PICTURE FILE(Form.out+"panel-options.png"; $picture; ".png")
				CANCEL
		End case 
End case 
