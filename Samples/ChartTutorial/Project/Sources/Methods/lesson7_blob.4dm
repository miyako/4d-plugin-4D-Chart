//%attributes = {}
// Exports without a file: a blob to send by HTTP or store in a field, or a picture.
// A PNG made by the plugin carries the document: open() makes it editable again.
#DECLARE($area : cs.Chart.Area) : Text
var $png : 4D.Blob
var $picture : Picture
var $width; $height : Integer

$area.clear()
$area.chart("pie"; {categories: ["Widgets"; "Gadgets"; "Gizmos"]; series: [{name: "Units"; values: [40; 35; 25]}]})
$png:=$area.toBlob("PNG")
$picture:=$area.picture()
PICTURE PROPERTIES($picture; $width; $height)
return "A "+String($png.size)+" byte PNG blob, and a "+String($width)+" × "+String($height)+" picture."
