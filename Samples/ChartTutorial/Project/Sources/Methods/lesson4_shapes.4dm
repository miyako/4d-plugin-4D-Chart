//%attributes = {}
// Rectangles (with rounded corners), ovals and lines, with their fill and line attributes.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.rectangle(30; 30; 230; 150; 12).fill("#DCEBFA").line("#1F6FB4"; 2)
$area.oval(280; 30; 480; 150).fill("#FCE3C8").line("#C0661A"; 3)
$area.line(30; 200; 480; 200; 3).line("#333333"; 2)  // 3: arrows at both ends
$area.line(30; 230; 480; 300; 2).line("#2E8B57"; 4)  // 2: an arrow at the end
$area.rectangle(30; 320; 480; 360).fill("#EEEEEE"; 3).line("#999999"; 1; 1)  // line pattern 1: none
$area.text("A rectangle"; 30; 80; 230; 100).font("Helvetica"; 14; ["bold"]; "#1F6FB4"; "center")
return "Shapes: rectangle(…; corner), oval(…), line(x1; y1; x2; y2; arrows)."
