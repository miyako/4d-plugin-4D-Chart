//%attributes = {}
// Colours for every series at once: a palette. "colorblind" stays readable for everyone.
// cornerRadius rounds the columns, gap spaces the categories (0-100).
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()) \
.options({palette: "colorblind"; cornerRadius: 6; gap: 40}) \
.legend(True; "bottom")
return "Palettes: \"default\", \"classic\", \"colorblind\", \"greys\", \"pastel\"."
