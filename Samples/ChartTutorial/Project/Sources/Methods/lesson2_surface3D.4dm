//%attributes = {}
// A 3D surface joins the values of every series and category into one sheet.
// surfaceColors: "bands" colours it by height; smoothing (0-3) rounds it.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.chart(cs.Chart.Type.me.surface3D; sample_quarters()).view(40; 30) \
.options({surfaceColors: "bands"; smoothing: 2; lighting: True})
return "3D surface. Types can be given by name or by code: cs.Chart.Type.me.surface3D is "+String(cs.Chart.Type.me.surface3D)+"."
