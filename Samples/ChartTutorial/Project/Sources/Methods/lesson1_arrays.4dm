//%attributes = {}
// The same chart with the plugin's command and 4D arrays. The values array holds every
// value of the first series, then every value of the second, and so on.
#DECLARE($area : cs.Chart.Area) : Text
var $chart : Integer
ARRAY TEXT($categories; 4)
ARRAY TEXT($series; 2)
ARRAY REAL($values; 8)
$categories{1}:="Q1"
$categories{2}:="Q2"
$categories{3}:="Q3"
$categories{4}:="Q4"
$series{1}:="North"
$series{2}:="South"
$values{1}:=120  // North
$values{2}:=135
$values{3}:=150
$values{4}:=170
$values{5}:=90  // South
$values{6}:=110
$values{7}:=105
$values{8}:=140

$area.clear()
$chart:=CT Chart arrays($area.ref; 2; 1; $categories; $series; $values)  // 2: column; 1: the default frame
ct_check($area; "CT Chart arrays")
return "CT Chart arrays made chart "+String($chart)+"."
