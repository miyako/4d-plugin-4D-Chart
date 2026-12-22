//%attributes = {}
// A combination chart: North as columns, its trend line, and South drawn as a line.
#DECLARE($area : cs.Chart.Area) : Text
var $data : Object
$data:=sample_quarters()
$data.series:=$data.series.slice(0; 2)

$area.clear()
$area.chart("column"; $data) \
.options({asLines: [2]; trend: "linear"; markers: "diamond"; palette: "pastel"}) \
.legend(True; "bottom")
return "asLines: [2] draws series 2 as a line; trend: \"linear\" adds trend lines."
