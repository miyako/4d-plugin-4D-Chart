//%attributes = {}
// A box plot: one box per series, from the quartiles of its values.
#DECLARE($area : cs.Chart.Area) : Text
var $data : Object
var $region : cs.RegionsEntity
var $amounts : Collection
$data:={categories: []; series: []}
For each ($region; ds.Regions.all().orderBy("ID"))
	$amounts:=ds.Sales.query("region = :1"; $region.name).extract("amount")
	$data.categories:=$amounts  // as many names as values
	$data.series.push({name: $region.name; values: $amounts})
End for each 

$area.clear()
$area.chart("box plot"; $data).options({mean: True; outliers: True})
return "Box plot: the spread of each region's sales; the diamond is the mean."
