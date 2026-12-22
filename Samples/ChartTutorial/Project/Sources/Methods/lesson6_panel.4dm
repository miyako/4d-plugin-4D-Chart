//%attributes = {}
// Menu commands run from code too: select the chart, then open its Options panel (4010).
// Panels need an area shown on a form; on an offscreen area they fail with error 4.
#DECLARE($area : cs.Chart.Area) : Text
var $chart : cs.Chart.Chart
$area.clear()
$chart:=$area.chart("column"; sample_quarters()).frame(20; 20; 520; 360)
$area.display("menuBar"; True)
CT SET ENTERABLE($area.ref; 1; 1)
CT SELECT($area.ref; $chart.id; 1)  // 1: select
CT DO COMMAND($area.ref; 4010)  // Chart > Options…
ct_check($area; "CT DO COMMAND")
return "The Options panel is open in the area: change something, then click OK or Cancel."
