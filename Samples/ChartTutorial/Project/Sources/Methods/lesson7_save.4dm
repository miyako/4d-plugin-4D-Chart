//%attributes = {}
// Saves the document in the plugin's own format (.4dct): charts stay charts, text stays
// text, and everything can be edited again after opening it.
#DECLARE($area : cs.Chart.Area) : Text
var $file : 4D.File
$file:=tutorial_output().file("sales.4dct")

$area.clear()
$area.chart("column"; sample_quarters()).frame(20; 60; 540; 360).legend(True; "bottom")
$area.text("Saved and opened again"; 20; 15; 560; 45).font("Helvetica"; 20; ["bold"]; "#1F3A5F")
$area.save($file)
return "Saved "+$file.fullName+" ("+String($file.size)+" bytes) in the Output folder."
