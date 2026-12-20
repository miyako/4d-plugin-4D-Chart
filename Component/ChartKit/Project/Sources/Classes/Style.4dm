// Colours and fonts as the plugin's commands take them: cs.Chart.Style.me.color("#1F6FB4").
shared singleton Class constructor
	
// A 4D Chart colour from "#RRGGBB", an object {red; green; blue} (0-255; CT RGB to color takes
// 16-bit components, so each is scaled by 257), a palette index
// object {index} (1-256), or a colour value already made by CT RGB to color.
Function color($value : Variant) : Integer
	var $hex : Text
	Case of 
		: (Value type($value)=Is text)
			$hex:=Replace string($value; "#"; "")
			If (Length($hex)#6)
				return 0
			End if 
			return CT RGB to color(This._hex(Substring($hex; 1; 2))*257; This._hex(Substring($hex; 3; 2))*257; This._hex(Substring($hex; 5; 2))*257)
		: (Value type($value)=Is object)
			If ($value.index#Null)
				return CT Index to color(Num($value.index))
			End if 
			return CT RGB to color(Num($value.red)*257; Num($value.green)*257; Num($value.blue)*257)
	End case 
	return Num($value)
	
// A font number from its name (0, the default font, when not found).
Function font($name : Text) : Integer
	return CT Font number($name)
	
// Text styles: plain 0, bold 1, italic 2, underline 4, outline 8, shadow 16; from a collection
// of names (["bold"; "italic"]) or a number.
Function textStyle($style : Variant) : Integer
	var $name : Text
	var $sum : Integer
	If (Value type($style)#Is collection)
		return Num($style)
	End if 
	For each ($name; $style)
		Case of 
			: ($name="bold")
				$sum:=$sum | 1
			: ($name="italic")
				$sum:=$sum | 2
			: ($name="underline")
				$sum:=$sum | 4
			: ($name="outline")
				$sum:=$sum | 8
			: ($name="shadow")
				$sum:=$sum | 16
		End case 
	End for each 
	return $sum
	
Function _hex($pair : Text) : Integer
	var $digits : Text
	var $value; $i; $at : Integer
	$digits:="0123456789abcdef"
	For ($i; 1; Length($pair))
		$at:=Position(Lowercase($pair[[$i]]); $digits)
		If ($at=0)
			return 0
		End if 
		$value:=($value*16)+$at-1
	End for 
	return $value
