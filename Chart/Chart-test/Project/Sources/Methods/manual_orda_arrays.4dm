//%attributes = {"invisible":true}
// Manual sample (docs/manual/05-data.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
var $area; $chart : Integer
var $regions : Collection
var $region : Text
$regions:=ds.Sales.all().distinct("region")
ARRAY TEXT($categories; 0)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 0)
COLLECTION TO ARRAY($regions; $categories)
$series{1}:="Total"
For each ($region; $regions)
	APPEND TO ARRAY($values; ds.Sales.query("region = :1"; $region).sum("amount"))
End for each 
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 6; 1; $categories; $series; $values)
// manual:end
ASSERT(CT Error=0)
ASSERT(Size of array($values)=Size of array($categories))
CT DELETE OFFSCREEN AREA($area)
