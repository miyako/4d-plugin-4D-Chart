//%attributes = {}
// Exports the document as PNG, SVG and PDF: the format follows the file's extension.
#DECLARE($area : cs.Chart.Area) : Text
var $output : 4D.Folder
var $name : Text
$output:=tutorial_output()

$area.clear()
$area.chart("line"; sample_quarters()).options({lineShape: "smooth"; markers: "circle"}).legend(True; "bottom")
For each ($name; ["sales.png"; "sales.svg"; "sales.pdf"])
	$area.save($output.file($name))
End for each 
return "Exported sales.png, sales.svg and sales.pdf to the Output folder."
