// A drawn object of an area: text, rectangle, oval or line. Setters return the shape.
//   $area.rectangle(10; 10; 200; 80; 8).fill("#EEF4FB").line("#1F6FB4"; 1)
property area : cs.Area
property id : Integer

Class constructor($area : cs.Area; $id : Integer)
	This.area:=$area
	This.id:=$id

// Fill colour ("#RRGGBB", {red; green; blue}, a colour value); $pattern 1 none, 2 background,
// 3 solid (default), 4-36 patterns.
Function fill($color : Variant; $pattern : Integer) : cs.Shape
	CT SET FILL ATTRIBUTES(This.area.ref; This.id; ($pattern=0) ? 3 : $pattern; cs.Style.me.color($color))
	This.area._check("CT SET FILL ATTRIBUTES")
	return This

// Line colour and width in points; $pattern as for fill.
Function line($color : Variant; $width : Real; $pattern : Integer) : cs.Shape
	CT SET LINE ATTRIBUTES(This.area.ref; This.id; ($pattern=0) ? 3 : $pattern; cs.Style.me.color($color); $width)
	This.area._check("CT SET LINE ATTRIBUTES")
	return This

// Text attributes; empty or Null values are left as they are. $style as
// cs.Chart.Style.textStyle; $justification "left", "center", "right".
Function font($font : Text; $size : Integer; $style : Variant; $color : Variant; $justification : Text) : cs.Shape
	var $just : Integer
	$just:=["left"; "center"; "right"].indexOf($justification)
	CT SET TEXT ATTRIBUTES(This.area.ref; This.id; ($font="") ? -1 : cs.Style.me.font($font); ($size=0) ? -1 : $size; ($style=Null) ? -1 : cs.Style.me.textStyle($style); ($color=Null) ? -1 : cs.Style.me.color($color); $just)
	This.area._check("CT SET TEXT ATTRIBUTES")
	return This

// Moves the object's top left corner, and sizes it when $width and $height are given.
Function frame($left : Real; $top : Real; $width : Real; $height : Real) : cs.Shape
	CT MOVE(This.area.ref; This.id; $left; $top)
	This.area._check("CT MOVE")
	If (Count parameters>=4)
		CT SIZE(This.area.ref; This.id; $width; $height)
		This.area._check("CT SIZE")
	End if
	return This

// The object's bounds: {left; top; right; bottom} in points.
Function get bounds() : Object
	var $left; $top; $right; $bottom : Real
	CT GET BOUNDARY(This.area.ref; This.id; $left; $top; $right; $bottom)
	This.area._check("CT GET BOUNDARY")
	return {left: $left; top: $top; right: $right; bottom: $bottom}

