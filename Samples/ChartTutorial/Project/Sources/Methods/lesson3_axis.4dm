//%attributes = {}
// The values axis from 0 to 200 in steps of 50, a value above each column, and colours
// chosen for two series. Colours: "#RRGGBB", {red; green; blue} or a 4D colour value.
#DECLARE($area : cs.Chart.Area) : Text
var $data : Object
$data:=sample_quarters()
$data.series:=$data.series.slice(0; 2)  // North and South

$area.clear()
$area.chart("column"; $data) \
.scale(0; 200; 50) \
.values("outsideTop"; "###0") \
.color(1; "#1F6FB4") \
.color(2; {red: 240; green: 140; blue: 40}) \
.legend(True; "bottom")
return "scale(minimum; maximum; step), values(position; format), color(series; colour)."
