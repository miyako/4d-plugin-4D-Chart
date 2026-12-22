//%attributes = {}
// Text objects: a frame (left; top; right; bottom, in points) and the text's font,
// size, style, colour and justification.
#DECLARE($area : cs.Chart.Area) : Text
$area.clear()
$area.text("4D Chart"; 20; 20; 560; 70).font("Helvetica"; 36; ["bold"]; "#1F3A5F"; "center")
$area.text("Charts, text and drawings in one document."; 20; 80; 560; 110).font("Helvetica"; 16; Null; "#555555"; "center")
$area.text("Left"; 20; 140; 560; 160).font("Helvetica"; 13; ["italic"]; Null; "left")
$area.text("Right"; 20; 170; 560; 190).font("Helvetica"; 13; ["underline"]; Null; "right")
$area.text("日本語も、Ünïcødé too."; 20; 200; 560; 230).font(""; 15; Null; "#B4441F"; "center")
return String($area.count())+" text objects."
