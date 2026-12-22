// Driven by process_form_test.
var $area; $chart; $destination; $error : Integer
var $previous; $pdf : Text
var $picture : Picture
$area:=OBJECT Get pointer(Object named; "processArea")->
Case of 
	: (Form event code=On Load)
		SET TIMER(10)
		
	: (Form event code=On Timer)
		Form.step:=Form.step+1
		Case of 
			: (Form.step=1)
				ARRAY TEXT($cat; 2)
				ARRAY TEXT($ser; 1)
				ARRAY REAL($val; 2)
				$cat{1}:="A"
				$cat{2}:="B"
				$ser{1}:="S"
				$val{1}:=1
				$val{2}:=2
				$chart:=CT Chart arrays($area; 2; 1; $cat; $ser; $val)
				// Destination 2, a file: the system print operation, without a dialog
				$pdf:=Form.out+"process_form.pdf"
				If (Test path name($pdf)=Is a document)
					DELETE DOCUMENT($pdf)
				End if 
				GET PRINT OPTION(Destination option; $destination; $previous)
				SET PRINT OPTION(Destination option; 2; $pdf)
				CT PRINT($area; 0; 0)
				$error:=CT Error
				Form.printError:=$error
				SET PRINT OPTION(Destination option; $destination; $previous)
				Form.pdf:=(Test path name($pdf)=Is a document)
				CT SELECT($area; $chart; 1)
				CT DO COMMAND($area; 4010)  // the Options panel
				$error:=CT Error
				Form.panelError:=$error
				
			: (Form.step=4)
				FORM SCREENSHOT($picture)
				WRITE PICTURE FILE(Form.out+"process_form.png"; $picture; ".png")
				CANCEL
		End case 
End case 
