//%attributes = {"invisible":true}
// Writes the chart images of docs/migration/images, rendered by the plugin (tool4d):
// tool4d --dataless --opening-mode interpreted --startup-method=migration_images --project=<Chart.4DProject>
var $out : 4D.Folder
var $kit : cs.Chart.Area
var $data : Object
$out:=File(Structure file; fk platform path).parent.parent.parent.parent.folder("docs/migration/images")
$out.create()
test_migration($out)

// What the extension options add (docs/chart-extensions.md)
$data:={categories: ["Jan"; "Feb"; "Mar"; "Apr"; "May"; "Jun"]; \
series: [{name: "North"; values: [12; 15; 14; 19; 23; 22]}; {name: "South"; values: [9; 11; 16; 14; 17; 21]}]}
$kit:=cs.Chart.Area.new()
$kit.size(560; 320)
$kit.chart("line"; $data; 3).options({lineShape: "smooth"; markers: "circle"; trend: "linear"; palette: "colorblind"}) \
.legend(True; "bottom").title("values"; "Orders")
$kit.save($out.file("04-extensions-line.png"))
$kit.clear()
$kit.chart("pie"; {categories: ["North"; "East"; "South"; "West"]; series: [{name: "2026"; values: [40; 25; 20; 15]}]}; 3) \
.options({donutHole: 50; palette: "pastel"}).legend(True; "right")
$kit.save($out.file("05-extensions-donut.png"))
$kit.clear()
$kit.chart("column"; $data; 3).options({asLines: [2]; cornerRadius: 4; palette: "colorblind"}).legend(True; "bottom")
$kit.save($out.file("06-extensions-combination.png"))
$kit.clear()
$kit.chart(10; {categories: ["Opening"; "Sales"; "Returns"; "Costs"; "Grants"]; \
series: [{name: "Cash"; values: [120; 90; -25; -60; 30]}]}; 3) \
.options({element2: 0}).legend(False).title("values"; "Cash")
$kit.save($out.file("07-extensions-waterfall.png"))
ASSERT($kit.ok)
$kit.close()
LOG EVENT(Into system standard outputs; "IMAGES "+String($out.files().length)+Char(Line feed); Information message)
