// Chart type codes by name: cs.Chart.Type.me.column, or cs.Chart.Type.me.code("3D column").
property area; column; picture; line; scatter; pie; polar; xy : Integer
property column3D; line3D; area3D; surface3D; triangle3D; spike3D : Integer

shared singleton Class constructor
	This.area:=1
	This.column:=2
	This.picture:=3
	This.line:=4
	This.scatter:=5
	This.pie:=6
	This.polar:=7
	This.xy:=8
	This.column3D:=100
	This.line3D:=101
	This.area3D:=102
	This.surface3D:=103
	This.triangle3D:=104
	This.spike3D:=105

// A type code from a code or a name ("column", "3D line", "line3D", "XY"); 0 if unknown.
Function code($type : Variant) : Integer
	var $name : Text
	If ((Value type($type)=Is real) | (Value type($type)=Is longint))
		return Num($type)
	End if 
	$name:=Replace string(Replace string(Lowercase(String($type)); " "; ""); "-"; "")
	If ($name="3d@")
		$name:=Substring($name; 3)+"3d"
	End if 
	Case of 
		: ($name="area")
			return This.area
		: ($name="column") | ($name="bar")
			return This.column
		: ($name="picture")
			return This.picture
		: ($name="line")
			return This.line
		: ($name="scatter")
			return This.scatter
		: ($name="pie")
			return This.pie
		: ($name="polar")
			return This.polar
		: ($name="xy")
			return This.xy
		: ($name="column3d")
			return This.column3D
		: ($name="line3d")
			return This.line3D
		: ($name="area3d")
			return This.area3D
		: ($name="surface3d") | ($name="surface")
			return This.surface3D
		: ($name="triangle3d") | ($name="triangle")
			return This.triangle3D
		: ($name="spike3d") | ($name="spike")
			return This.spike3D
	End case 
	return 0
