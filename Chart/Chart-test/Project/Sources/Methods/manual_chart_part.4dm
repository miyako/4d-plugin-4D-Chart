//%attributes = {"invisible":true}
// Manual sample (docs/manual/04-chart-types.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
var $area; $chart; $pattern; $color; $font; $size; $style : Integer
ARRAY TEXT($categories; 2)
ARRAY TEXT($series; 2)
ARRAY REAL($values; 4)
$categories{1}:="A"
$categories{2}:="B"
$series{1}:="2025"
$series{2}:="2026"
$values{1}:=3
$values{2}:=5
$values{3}:=4
$values{4}:=6
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 200; 3; CT Index to color(216))  // part 8: series 2 (2 x 100)
CT SET CHART TEXT ATTRIBUTES($area; $chart; 4; 0; -1; 11; 2; -1)  // part 4: category labels, 11 pt italic
CT SET CHART LINE ATTRIBUTES($area; $chart; 3; 2; 3; CT Index to color(250); 0.5)  // part 3: values axis line
CT GET CHART FILL ATTRIBUTES($area; $chart; 8; 200; $pattern; $color)
CT GET CHART TEXT ATTRIBUTES($area; $chart; 4; 0; $font; $size; $style; $color)
// manual:end
ASSERT(CT Error=0)
ASSERT(($size=11) & ($style=2))
CT DELETE OFFSCREEN AREA($area)
