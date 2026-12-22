//%attributes = {}
// A bubble chart: each pair of series is Y and the bubble's size; categories are the X values.
// ChartKit's categories are text, so numbers go through CT Chart arrays; cs.Chart.Chart then
// wraps the chart it made.
#DECLARE($area : cs.Chart.Area) : Text
var $id : Integer
var $chart : cs.Chart.Chart
ARRAY REAL($price; 0)
ARRAY TEXT($series; 0)
ARRAY REAL($values; 0)
COLLECTION TO ARRAY([10; 25; 32; 48]; $price)
COLLECTION TO ARRAY(["Margin"; "Sales"]; $series)
COLLECTION TO ARRAY([12; 25; 18; 30; 40; 90; 60; 150]; $values)  // margins, then sales

$area.clear()
$id:=CT Chart arrays($area.ref; cs.Chart.Type.me.bubble; 1; $price; $series; $values)
ct_check($area; "CT Chart arrays")
$chart:=cs.Chart.Chart.new($area; $id)
$chart.options({bubbleSize: 25}).title("category"; "Price").title("values"; "Margin %")
return "Bubble: price, margin, and sales as the bubble's area."
