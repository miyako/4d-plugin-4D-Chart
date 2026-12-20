//%attributes = {"invisible":true}
// Manual sample (docs/manual/07-chartkit.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area : cs.Chart.Area
var $card : cs.Chart.Shape
$area:=cs.Chart.Area.new().size(360; 140)
$card:=$area.rectangle(10; 10; 350; 130; 12).fill("#EEF4FB").line("#1F6FB4"; 1.5)
$area.text("Open tickets"; 30; 28; 330; 52).font("Helvetica"; 16; ["bold"]; "#1F3A5F"; "left")
$area.text("128"; 30; 60; 330; 110).font("Helvetica"; 40; []; "#1F6FB4"; "left")
$area.line(200; 100; 330; 70; 2).line("#2E9E47"; 2)
$area.save($folder.file("chartkit-shapes.png"))
ASSERT($area.ok & ($area.count()=4) & ($card.bounds.right=350))  // manual:hide
$area.close()
// manual:end
