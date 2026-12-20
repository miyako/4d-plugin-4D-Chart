//%attributes = {"invisible":true}
// The manual's samples that need records, run by test_manual (and manual_images) in a second
// tool4d with a fresh data file. #DECLARE: the folder the samples write their images to.
#DECLARE($out : 4D.Folder)
var $i : Integer
var $param : Text
If ($out=Null)
	// manual_images passes the folder as --user-param
	$param:=""
	If (Get database parameter(User param value; $param)>=0) && ($param#"")
		$out:=Folder($param)
	End if 
End if 
If (Records in table([Sales])=0)
	For ($i; 1; 12)
		CREATE RECORD([Sales])
		[Sales]region:=["North"; "South"; "East"][($i-1)%3]
		[Sales]quarter:="Q"+String((($i-1)\3)+1)
		[Sales]amount:=[120; 90; 60; 150; 110; 80; 140; 130; 95; 180; 120; 140][$i-1]
		SAVE RECORD([Sales])
	End for 
End if 
manual_chart_selection
manual_chart_data($out)
manual_update_chart
manual_orda($out)
manual_orda_arrays
manual_field_reference
If (Is macOS)  // the PDF file destination (3) exists on macOS only: never print to a real printer
	manual_print_merge($out)
End if 
LOG EVENT(Into system standard outputs; "PASS"+Char(Line feed); Information message)
