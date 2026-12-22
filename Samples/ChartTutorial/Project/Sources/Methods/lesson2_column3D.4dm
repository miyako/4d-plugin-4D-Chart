//%attributes = {}
// 3D charts: columns in rows, one row per series. view() turns and tilts the chart;
// shape is "box", "cylinder", "cone" or "pyramid", and lighting shades the faces.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("3D column"; sample_quarters()).view(35; 25).options({shape: "cylinder"; lighting: True})
return "3D column, turned 35° and tilted 25°. Other 3D types: \"3D line\", \"3D area\", \"3D surface\", \"3D triangle\", \"3D spike\"."
