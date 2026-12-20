//%attributes = {"invisible":true}
// Manual sample (docs/manual/07-chartkit.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
var $area : cs.Chart.Area
var $svg; $pdf : 4D.Blob
var $picture : Picture
$area:=cs.Chart.Area.new()
$area.chart("pie"; {categories: ["Yes"; "No"]; series: [{name: "Votes"; values: [64; 36]}]})
$svg:=$area.toBlob("SVG")  // for a web page
$pdf:=$area.toBlob("PDF")  // for a report
$picture:=$area.picture()  // PNG with the document inside, for a picture field
$area.close()
// manual:end
ASSERT(($svg#Null) && ($svg.size>0))
ASSERT(($pdf#Null) && ($pdf.size>0))
ASSERT(Picture size($picture)>0)
