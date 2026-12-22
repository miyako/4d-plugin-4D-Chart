//%attributes = {}
// The same area as a read-only viewer: no menus, no tools, no editing.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart("column"; sample_quarters()).frame(20; 20; 520; 360).legend(True; "bottom")
$area.display("menuBar"; False).display("chartTools"; False).display("objectTools"; False)
CT SET ENTERABLE($area.ref; 0; 1)
return "Viewer: the chart can be seen, not changed."
