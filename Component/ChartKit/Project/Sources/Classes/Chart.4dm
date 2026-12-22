// A chart object of an area. Setters return the chart, so calls chain:
//   $chart.type("line").options({lineShape: "smooth"; markers: "circle"}).legend(True; "bottom")
// Failures go to the area's .errors.
property area : cs.Area
property id : Integer

Class constructor($area : cs.Area; $id : Integer)
	This.area:=$area
	This.id:=$id

// The chart type code (see cs.Chart.Type).
Function get kind() : Integer
	var $type : Integer
	$type:=CT Get chart type(This.area.ref; This.id)
	This.area._check("CT Get chart type")
	return $type

// Changes the type (a code or a name); its options go back to that type's defaults.
Function type($type : Variant) : cs.Chart
	CT SET CHART TYPE(This.area.ref; This.id; cs.Type.me.code($type))
	This.area._check("CT SET CHART TYPE")
	return This

// Sets options by name, keeping the others. Names, with the chart types they apply to:
//   horizontal (Boolean; area, column, line, scatter, picture), stacking ("none", "stacked",
//   "proportional"), overlap and gap (0-100; column, picture), points (Boolean; line),
//   startAngle (0-360; pie), and the extension options of every type: palette (0-4 or
//   "default", "classic", "colorblind", "greys", "pastel"), logarithmic (Boolean), lineShape
//   ("straight", "smooth", "step"), markers ("default", "none", "circle", "square", "diamond",
//   "triangle"), trend ("none", "linear", "average"), averagePeriod (2-100), donutHole (0-90),
//   cornerRadius (0-20), leaderLines (Boolean), secondAxis and asLines (collections of series
//   numbers, from 1), and for 3D charts lighting (Boolean; faces shaded by their angle to a
//   light), perspective (Boolean), shape ("box", "cylinder", "cone", "pyramid"; 3D column),
//   surfaceColors ("shades", "bands"), smoothing (0-3), contours, floorMap and colorScale
//   (Booleans; 3D surface), shadow (Boolean). Any element by number: {element21: 1}.
// The extension types' own options: bubble: bubbleSize (1-100), negativeSizes ("hidden",
//   "hollow"); waterfall: horizontal, total (Boolean), gap (0-100); stock: stockStyle
//   ("candlestick", "ohlc", "highLow"); histogram: bins (0 automatic, 1-200), cumulative
//   (Boolean), binsAs ("counts", "percent"); box plot: whiskers ("minMax", "iqr"), outliers and
//   mean (Boolean); heat map: colorScale ("sequential", "diverging"; on other charts colorScale is
//   the 3D surface option), cellValues (Boolean).
Function options($options : Object) : cs.Chart
	var $name : Text
	var $element; $type; $i; $mask; $bit : Integer
	var $value : Variant
	ARRAY INTEGER($codes; 0)
	CT GET CHART OPTIONS(This.area.ref; This.id; $codes)
	If (Not(This.area._check("CT GET CHART OPTIONS")))
		return This
	End if
	$type:=This.kind
	For each ($name; $options)
		$value:=$options[$name]
		$element:=0
		$bit:=-1
		Case of
			: ($name="horizontal")
				$element:=1
				$value:=Bool($value) ? 1 : 0
			: ($name="stacking")
				$element:=2
				$value:=(Value type($value)=Is text) ? (["none"; "stacked"; "proportional"].indexOf($value)) : $value
			: ($name="overlap")
				$element:=3
			: ($name="gap")
				$element:=($type=10) ? 3 : 4  // a waterfall's gap is element 3
			: ($name="points")
				$element:=3
				$value:=Bool($value) ? 1 : 0
			: ($name="startAngle")
				$element:=1
			: ($name="bubbleSize") | ($name="bins")
				$element:=1
			: ($name="negativeSizes")
				$element:=2
				$value:=(Value type($value)=Is text) ? (["hidden"; "hollow"].indexOf($value)) : $value
			: ($name="total") | ($name="cumulative") | ($name="outliers") | ($name="cellValues")
				$element:=2
				$value:=Bool($value) ? 1 : 0
			: ($name="stockStyle")
				$element:=1
				$value:=(Value type($value)=Is text) ? (["candlestick"; "ohlc"; "highLow"].indexOf($value)) : $value
			: ($name="binsAs")
				$element:=3
				$value:=(Value type($value)=Is text) ? (["counts"; "percent"].indexOf($value)) : $value
			: ($name="whiskers")
				$element:=1
				$value:=(Value type($value)=Is text) ? (["minMax"; "iqr"].indexOf($value)) : $value
			: ($name="mean")
				$element:=3
				$value:=Bool($value) ? 1 : 0
			: ($name="colorScale") & ($type=14)
				// A heat map's colour scale; for 3D surfaces colorScale is a bit of element 38 (below).
				$element:=1
				$value:=(Value type($value)=Is text) ? (["sequential"; "diverging"].indexOf($value)) : $value
			: ($name="logarithmic")
				$element:=21
				$value:=Bool($value) ? 1 : 0
			: ($name="lineShape")
				$element:=23
				$value:=(Value type($value)=Is text) ? (["straight"; "smooth"; "step"].indexOf($value)) : $value
			: ($name="markers")
				$element:=24
				$value:=(Value type($value)=Is text) ? (["default"; "none"; "circle"; "square"; "diamond"; "triangle"].indexOf($value)) : $value
			: ($name="trend")
				$element:=25
				$value:=(Value type($value)=Is text) ? (["none"; "linear"; "average"].indexOf($value)) : $value
			: ($name="averagePeriod")
				$element:=26
			: ($name="donutHole")
				$element:=27
			: ($name="cornerRadius")
				$element:=28
			: ($name="leaderLines")
				$element:=29
				$value:=Bool($value) ? 1 : 0
			: ($name="secondAxis") | ($name="asLines")
				$element:=($name="secondAxis") ? 30 : 31
				$mask:=0
				If (Value type($value)=Is collection)
					For each ($i; $value)
						$mask:=$mask | (1 << ($i-1))
					End for each
					$value:=$mask
				End if
			: ($name="lighting")
				$element:=33
				$value:=Bool($value) ? 1 : 0
			: ($name="perspective") | ($name="shadow")
				$element:=($name="perspective") ? 34 : 39
				$value:=Bool($value) ? 1 : 0
			: ($name="shape")
				$element:=35
				$value:=(Value type($value)=Is text) ? (["box"; "cylinder"; "cone"; "pyramid"].indexOf($value)) : $value
			: ($name="surfaceColors")
				$element:=36
				$value:=(Value type($value)=Is text) ? (["shades"; "bands"].indexOf($value)) : $value
			: ($name="smoothing")
				$element:=37
			: ($name="contours") | ($name="floorMap") | ($name="colorScale")
				// Bits of element 38
				$element:=38
				$bit:=["contours"; "floorMap"; "colorScale"].indexOf($name)
			: ($name="palette")
				$element:=32
				$value:=(Value type($value)=Is text) ? (["default"; "classic"; "colorblind"; "greys"; "pastel"].indexOf($value)) : $value
			: ($name="element@")
				$element:=Num(Substring($name; 8))
		End case
		If ($element>0)
			If ($element>Size of array($codes))
				// The extension block (elements 21-40) comes after the type's own elements.
				ARRAY INTEGER($codes; ($element>20) ? 40 : $element)
			End if
			If ($bit>=0)
				$codes{$element}:=Bool($value) ? ($codes{$element} ?+ $bit) : ($codes{$element} ?- $bit)
			Else 
				$codes{$element}:=Num($value)
			End if
		End if
	End for each
	CT SET CHART OPTIONS(This.area.ref; This.id; $codes)
	This.area._check("CT SET CHART OPTIONS")
	return This

// Shows or hides the legend; $location: "topLeft", "bottomLeft", "topRight", "bottomRight",
// "left", "right" (default), "top", "bottom".
Function legend($show : Boolean; $location : Text) : cs.Chart
	var $code : Integer
	$code:=["topLeft"; "bottomLeft"; "topRight"; "bottomRight"; "left"; "right"; "top"; "bottom"].indexOf($location)+1
	CT SET LEGEND ATTRIBUTES(This.area.ref; This.id; $show ? 1 : 0; 1; -1; -1; ($code=0) ? -1 : $code; 0; 0)
	This.area._check("CT SET LEGEND ATTRIBUTES")
	return This

// An axis title: $axis "category", "series" or "values". The category title goes below the
// chart, the values title to its left, rotated; "" removes the title.
Function title($axis : Text; $text : Text) : cs.Chart
	var $code; $position; $orientation : Integer
	$code:=["category"; "series"; "values"].indexOf($axis)
	$position:=($text="") ? 0 : (($code=2) ? 2 : 3)
	$orientation:=($code=2) ? 3 : 0
	CT SET TITLE ATTRIBUTES(This.area.ref; This.id; $code; $position; $orientation; $text)
	This.area._check("CT SET TITLE ATTRIBUTES")
	return This

// Value labels: $position "none", "outsideTop" (default when shown), "insideTop",
// "insideMiddle", "insideBottom", "axis"; $format a 4D number format.
Function values($position : Text; $format : Text) : cs.Chart
	var $code : Integer
	$code:=["none"; "outsideTop"; "outsideBottom"; "insideTop"; "insideMiddle"; "insideBottom"; "axis"].indexOf($position)
	CT SET VALUE ATTRIBUTES(This.area.ref; This.id; ($code<0) ? 1 : $code; 1; -1; $format)
	This.area._check("CT SET VALUE ATTRIBUTES")
	return This

// The values axis scale; Null for an automatic minimum, maximum or step.
Function scale($minimum : Variant; $maximum : Variant; $step : Variant) : cs.Chart
	CT SET REAL SCALE(This.area.ref; This.id; ($minimum=Null) ? 1 : 0; ($maximum=Null) ? 1 : 0; ($step=Null) ? 1 : 0; 1; Num($minimum); Num($maximum); Num($step); 0)
	This.area._check("CT SET REAL SCALE")
	return This

// A series' colour (series from 1): "#RRGGBB", {red; green; blue} or a colour value.
Function color($series : Integer; $color : Variant) : cs.Chart
	var $value : Integer
	$value:=cs.Style.me.color($color)
	CT SET CHART FILL ATTRIBUTES(This.area.ref; This.id; 8; $series*100; 3; $value)
	This.area._check("CT SET CHART FILL ATTRIBUTES")
	CT SET CHART LINE ATTRIBUTES(This.area.ref; This.id; 8; $series*100; 3; $value; -1)
	This.area._check("CT SET CHART LINE ATTRIBUTES")
	return This

// The text of a part: $part "labels", "titles" or "legend"; $style as cs.Chart.Style.textStyle.
Function font($part : Text; $font : Text; $size : Integer; $style : Variant; $color : Variant) : cs.Chart
	var $type; $axis : Integer
	$type:=Choose(["labels"; "titles"; "legend"].indexOf($part)+1; 0; 4; 5; 2)
	For ($axis; 0; ($type=2) ? 0 : 2)
		CT SET CHART TEXT ATTRIBUTES(This.area.ref; This.id; $type; $axis; ($font="") ? -1 : cs.Style.me.font($font); ($size=0) ? -1 : $size; ($style=Null) ? -1 : cs.Style.me.textStyle($style); ($color=Null) ? -1 : cs.Style.me.color($color))
		This.area._check("CT SET CHART TEXT ATTRIBUTES")
	End for
	return This

// The view of a 3D chart, in degrees: any rotation (taken modulo 360, so -30 is 330) and an
// elevation of 0-90.
Function view($rotation : Real; $elevation : Real) : cs.Chart
	$rotation:=$rotation-(360*Int($rotation/360))
	If ($rotation<0)
		$rotation:=$rotation+360
	End if
	CT SET 3D VIEW(This.area.ref; This.id; $rotation; $elevation)
	This.area._check("CT SET 3D VIEW")
	return This

// Moves and sizes the chart, in points.
Function frame($left : Real; $top : Real; $width : Real; $height : Real) : cs.Chart
	CT MOVE(This.area.ref; This.id; $left; $top)
	This.area._check("CT MOVE")
	CT SIZE(This.area.ref; This.id; $width; $height)
	This.area._check("CT SIZE")
	return This

// Rebuilds a chart made from records (CT Chart selection, CT Chart data) from the current
// selection.
Function update() : cs.Chart
	CT UPDATE CHART(This.area.ref; This.id; 0)
	This.area._check("CT UPDATE CHART")
	return This

