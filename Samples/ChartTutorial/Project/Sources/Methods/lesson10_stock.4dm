//%attributes = {}
// A stock chart: four series are open, high, low and close.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("stock"; {categories: ["Mon"; "Tue"; "Wed"; "Thu"; "Fri"]; series: [\
{name: "Open"; values: [50; 54; 53; 58; 56]}; \
{name: "High"; values: [56; 57; 60; 61; 63]}; \
{name: "Low"; values: [48; 51; 52; 54; 55]}; \
{name: "Close"; values: [54; 53; 58; 56; 62]}]}) \
.options({stockStyle: "candlestick"})
return "Stock styles: \"candlestick\", \"ohlc\", \"highLow\"."
