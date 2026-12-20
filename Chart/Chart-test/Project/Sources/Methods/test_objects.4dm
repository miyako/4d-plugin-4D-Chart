//%attributes = {"invisible":true,"preemptive":"capable"}
var $area; $text; $line; $rect; $oval; $poly; $id : Integer
var $l; $t; $r; $b : Real

$area:=CT New offscreen area
ASSERT($area>0)

$text:=CT Draw text($area; 10; 10; 200; 40; "Hello 日本語 😀")
$line:=CT Draw line($area; 10; 50; 200; 80; 3)
$rect:=CT Draw rectangle($area; 20; 100; 120; 160; 8)
$oval:=CT Draw oval($area; 140; 100; 220; 160)
ARRAY REAL($h; 3)
ARRAY REAL($v; 3)
$h{1}:=0
$h{2}:=50
$h{3}:=25
$v{1}:=200
$v{2}:=200
$v{3}:=240
$poly:=CT Array to polygon($area; $h; $v)
ASSERT($text>0)
ASSERT($poly>$oval)

ASSERT(CT Count($area; -1)=5)
ASSERT(CT Count($area; 0)=0)
ASSERT(CT Get ID($area; -1; 3)=$rect)
ASSERT(CT Get object type($area; $text)=1)
ASSERT(CT Get object type($area; $rect)=6)
ASSERT(CT Get object type($area; $poly)=7)
ASSERT(CT Get object type($area; $oval)=8)
ASSERT(CT Get object type($area; $line)=10)

CT GET BOUNDARY($area; $rect; $l; $t; $r; $b)
ASSERT($l=20)
ASSERT($t=100)
ASSERT($r=120)
ASSERT($b=160)

CT SELECT($area; $rect; 1)
ASSERT(CT Count($area; 0)=1)
CT MOVE($area; 0; 300; 310)
CT SIZE($area; 0; 50; -1)
CT GET BOUNDARY($area; $rect; $l; $t; $r; $b)
ASSERT($l=300)
ASSERT($t=310)
ASSERT($r=350)
ASSERT($b=370)

// Attributes with scopes and "no change" values
CT SET FILL ATTRIBUTES($area; $rect; 3; CT Index to color(10))
var $pattern; $color : Integer
var $width : Real
CT GET FILL ATTRIBUTES($area; $rect; $pattern; $color)
ASSERT($pattern=3)
ASSERT($color=CT Index to color(10))
CT SET LINE ATTRIBUTES($area; -1; -1; -1; 2.5)
CT GET LINE ATTRIBUTES($area; $oval; $pattern; $color; $width)
ASSERT($width=2.5)

var $fontID; $size; $style; $just : Integer
CT SET TEXT ATTRIBUTES($area; $text; CT Font number("Helvetica"); 18; 1; CT Index to color(5); 1)
CT GET TEXT ATTRIBUTES($area; $text; $fontID; $size; $style; $color; $just)
ASSERT($size=18)
ASSERT($style=1)
ASSERT($just=1)
ASSERT($fontID=CT Font number("Helvetica"))

// Reference numbers
CT SET REFNUM($area; $oval; 42)
ASSERT(CT Get refnum($area; $oval)=42)

// Highlight in text objects
var $first; $last : Integer
CT SET HIGHLIGHT($area; $text; 0; 5)
CT GET HIGHLIGHT($area; $first; $last)
ASSERT($first=0)
ASSERT($last=5)

// Per-character styles: scope -3 is the highlighted characters
CT SET HIGHLIGHT($area; $text; 1; 3)
CT SET TEXT ATTRIBUTES($area; -3; -1; 30; 2; CT Index to color(9); -1)
ASSERT(CT Error=0)
CT GET TEXT ATTRIBUTES($area; -3; $fontID; $size; $style; $color; $just)
ASSERT($size=30)
ASSERT($style=2)
ASSERT($color=CT Index to color(9))
ASSERT($just=1)  // the object's justification
CT GET TEXT ATTRIBUTES($area; $text; $fontID; $size; $style; $color; $just)
ASSERT($size=18)  // the object's own style is unchanged
CT SET HIGHLIGHT($area; $text; 0; 1)
CT GET TEXT ATTRIBUTES($area; -3; $fontID; $size; $style; $color; $just)
ASSERT($size=18)

// Multiple objects
ARRAY LONGINT($ids; 2)
ARRAY INTEGER($patterns; 2)
ARRAY LONGINT($colors; 2)
$ids{1}:=$rect
$ids{2}:=$oval
$patterns{1}:=5
$patterns{2}:=6
$colors{1}:=CT Index to color(20)
$colors{2}:=CT Index to color(30)
CT SET FILLS ATTRIBUTES($area; $ids; $patterns; $colors)
CT GET FILL ATTRIBUTES($area; $oval; $pattern; $color)
ASSERT($pattern=6)
ASSERT($color=CT Index to color(30))

CT SELECT($area; -1; 1)
CT ALIGN($area; 0; 1; 0)
CT GET BOUNDARY($area; $oval; $l; $t; $r; $b)
ASSERT($l=0)

CT DO COMMAND($area; 2006)  // Clear
ASSERT(CT Count($area; -1)=0)
CT DO COMMAND($area; 2001)  // Undo
ASSERT(CT Count($area; -1)=5)

CT DELETE OFFSCREEN AREA($area)
ASSERT(CT Error=0)
