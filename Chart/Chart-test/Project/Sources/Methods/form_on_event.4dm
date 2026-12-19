//%attributes = {"invisible":true}
#DECLARE($area : Integer; $event : Integer; $p3 : Integer; $p4 : Integer)
var $file : 4D.File
$file:=Folder(fk logs folder).file("form_events.txt")
If ($file.exists)
	$file.setText($file.getText()+String($event)+"\n")
Else 
	$file.setText(String($event)+"\n")
End if 
