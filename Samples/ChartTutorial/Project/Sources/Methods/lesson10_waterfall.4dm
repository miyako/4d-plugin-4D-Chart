//%attributes = {}
// A waterfall: one series of changes, each bar starting where the last one ended.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("waterfall"; {categories: ["Start"; "New"; "Upsell"; "Churn"; "Refunds"]; series: [\
{name: "Revenue"; values: [120; 60; 35; -40; -15]}]}) \
.options({total: True}).values("outsideTop"; "###0;-###0")
return "Waterfall: increases, decreases, and the total."
