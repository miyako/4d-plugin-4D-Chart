//%attributes = {"invisible":true}
// Manual sample (docs/manual/07-chartkit.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area : cs.Chart.Area
var $chart : cs.Chart.Chart
$area:=cs.Chart.Area.new()  // an offscreen area
$chart:=$area.chart("column"; {categories: ["Q1"; "Q2"; "Q3"; "Q4"]; \
series: [{name: "North"; values: [120; 150; 140; 180]}; {name: "South"; values: [90; 110; 130; 120]}]})
$chart.options({palette: "colorblind"; cornerRadius: 4}) \
.legend(True; "bottom") \
.title("values"; "Units sold") \
.values("outsideTop"; "###0")
$area.save($folder.file("chartkit-first.png"))
If (Not($area.ok))
	// $area.errors: a collection of {code; message; command}
End if 
ASSERT($area.ok)  // manual:hide
$area.close()
// manual:end
