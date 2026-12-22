//%attributes = {"invisible":true}
// Screenshots of the interactive area for docs/migration/images, in real 4D (tool4d has no
// forms): 4D --project <Chart.4DProject> --dataless --opening-mode interpreted --user-param migration_shots
var chartArea : Integer  // the migration_form plugin area variable
var $form : Object
var $window : Integer
var $out : 4D.Folder
$out:=File(Structure file; fk platform path).parent.parent.parent.parent.folder("docs/migration/images")
$out.create()
$form:={out: $out.platformPath}
$window:=Open form window("migration_form"; Plain form window; 100; 100)
DIALOG("migration_form"; $form)
CLOSE WINDOW($window)
TEXT TO DOCUMENT(Get 4D folder(Logs folder)+"migration_shots.json"; JSON Stringify({errors: $form.errors; optionsError: $form.optionsError}))
