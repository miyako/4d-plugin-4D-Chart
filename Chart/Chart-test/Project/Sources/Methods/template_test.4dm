//%attributes = {"invisible":true}
// Real 4D only (tool4d has no forms): templates for areas on forms. Writes template_result.json
// to the Logs folder. Run: 4D --project <Chart.4DProject> --dataless --user-param template_test
var templateArea : Integer  // the template_form plugin area variable
var $result; $saved : Object
var $template : Text
var $area; $id; $window : Integer
$result:=New object("out"; Get 4D folder(Logs folder))
$template:=Get 4D folder(Database folder)+"templateArea_"
If (Test path name($template)=Is a document)
	DELETE DOCUMENT($template)
End if 
// A template: a rectangle and a text
$area:=CT New offscreen area
$id:=CT Draw rectangle($area; 20; 20; 200; 120; 0)
$id:=CT Draw text($area; 20; 140; 300; 180; "From the template")
CT SAVE DOCUMENT($area; $template; ""; 0)
CT DELETE OFFSCREEN AREA($area)
$result.templateWritten:=(Test path name($template)=Is a document)
// The form's area starts from it; Save as Template adds the oval drawn there
$window:=Open form window("template_form"; Plain form window; 100; 100)
DIALOG("template_form"; $result)
CLOSE WINDOW($window)
$saved:=JSON Parse(Document to text($template; "UTF-8"))
$result.countSaved:=$saved.objects.length
DELETE DOCUMENT($template)
$result.pass:=$result.templateWritten & ($result.countLoaded=2) & ($result.saveError=0) & ($result.countSaved=3)
TEXT TO DOCUMENT($result.out+"template_result.json"; JSON Stringify($result; *))
