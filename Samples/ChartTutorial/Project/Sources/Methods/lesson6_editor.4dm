//%attributes = {}
// The area on a form is an editor: show its menu bar and tool bars and let the user edit.
// Click the chart, then try the menus, double-click an axis or a legend, drag a corner.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()).frame(20; 20; 520; 360).legend(True; "bottom")
$area.display("menuBar"; True).display("chartTools"; True).display("objectTools"; True)
CT SET ENTERABLE($area.ref; 1; 1)  // enterable; 1: never shown as a button
return "Editor: menus, chart tools and object tools are shown. Undo is in the Edit menu."
