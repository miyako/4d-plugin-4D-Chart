//%attributes = {"invisible":true}
// Manual sample (docs/manual/04-chart-types.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
#DECLARE($out : 4D.Folder)
// manual:begin
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
$folder:=($out#Null) ? $out : Folder(Temporary folder; fk platform path)  // manual:hide
var $area; $chart : Integer
ARRAY TEXT($sources; 4)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 4)
$sources{1}:="Search"
$sources{2}:="Direct"
$sources{3}:="Social"
$sources{4}:="Email"
$series{1}:="Visits"
$values{1}:=46
$values{2}:=27
$values{3}:=17
$values{4}:=10
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 6; 1; $sources; $series; $values)
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)
ARRAY INTEGER($options; 32)
$options{27}:=45  // a hole of 45% of the radius: a donut
$options{29}:=1  // leader lines to labels outside the slices
CT SET CHART OPTIONS($area; $chart; $options)
CT SET VALUE ATTRIBUTES($area; $chart; 1; 5; 0; "")  // outside, "category (percentage)"
CT EXPLODE PIE($area; $chart; 1; 8)  // pull the first slice out by 8% of the radius
CT SAVE DOCUMENT($area; $folder.file("donut.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
// manual:end
ASSERT(CT Error=0)
