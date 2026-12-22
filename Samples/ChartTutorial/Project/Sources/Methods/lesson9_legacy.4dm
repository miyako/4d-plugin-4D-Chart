//%attributes = {}
// Classic 4D Chart code: arrays, area numbers, object IDs and part codes. It runs as it is.
// CT RGB to color takes 16-bit components (0-65535), as it always did.
#DECLARE($area : cs.Chart.Area) : Text
var $ref; $chart; $text : Integer
var $message : Text
ARRAY TEXT($categories; 0)
ARRAY TEXT($series; 0)
ARRAY REAL($values; 0)
COLLECTION TO ARRAY(sample_quarters().categories; $categories)
COLLECTION TO ARRAY(sample_quarters().series.extract("name"); $series)
COLLECTION TO ARRAY(sample_quarters().series.extract("values").flat(); $values)
$ref:=$area.ref

$area.clear()
$chart:=CT Chart arrays($ref; 2; 1; $categories; $series; $values)  // 2: column
CT MOVE($ref; $chart; 20; 60)
CT SIZE($ref; $chart; 540; 360)
CT SET LEGEND ATTRIBUTES($ref; $chart; 1; 1; -1; -1; 8; 0; 0)  // shown, at the bottom (8)
CT SET TITLE ATTRIBUTES($ref; $chart; 2; 2; 3; "Sales")  // values axis (2): left, rotated
CT SET CHART FILL ATTRIBUTES($ref; $chart; 8; 100; 3; CT RGB to color(0x1F1F; 0x6F6F; 0xB4B4))  // series 1
$text:=CT Draw text($ref; 20; 15; 560; 45; "Sales by region")
CT SET TEXT ATTRIBUTES($ref; $text; CT Font number("Helvetica"); 20; 1; CT RGB to color(0x1F1F; 0x3A3A; 0x5F5F); 0)  // bold, left
If (CT Error($message)#0)  // the last command's error, if any
	return "CT Error: "+$message
End if 
return "CT commands: chart "+String($chart)+", text "+String($text)+"."
