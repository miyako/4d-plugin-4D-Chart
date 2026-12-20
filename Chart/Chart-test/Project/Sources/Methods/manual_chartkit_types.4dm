//%attributes = {"invisible":true}
// Manual sample (docs/manual/07-chartkit.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area : cs.Chart.Area
var $data : Object
$data:={categories: ["Jan"; "Feb"; "Mar"; "Apr"; "May"]; series: [{name: "Visits"; values: [320; 410; 380; 460; 520]}]}
$area:=cs.Chart.Area.new()
$area.chart(cs.Chart.Type.me.line; $data) \
.options({lineShape: "smooth"; markers: "circle"; trend: "linear"}) \
.color(1; "#1F6FB4") \
.scale(0; 600; 100) \
.font("labels"; "Helvetica"; 11; Null; "#555555") \
.legend(False)
$area.save($folder.file("chartkit-line.png"))
ASSERT($area.ok)  // manual:hide
$area.close()
// manual:end
