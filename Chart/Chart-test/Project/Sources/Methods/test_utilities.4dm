//%attributes = {"invisible":true,"preemptive":"capable"}
var $color; $r; $g; $b : Integer

$color:=CT RGB to color(65535; 0; 0)
ASSERT($color=0x00FF0000)
CT COLOR TO RGB($color; $r; $g; $b)
ASSERT($r=65535)
ASSERT($g=0)
ASSERT($b=0)

ASSERT(CT Index to color(1)=0x00FFFFFF)
ASSERT(CT Index to color(256)=0)
ASSERT(CT Color to index(0)=256)
ASSERT(CT Color to index(CT Index to color(37))=37)

var $font : Integer
$font:=CT Font number("Times New Roman")
ASSERT($font>0)
ASSERT(CT Font name($font)="Times New Roman")
ASSERT(CT Font number("Times New Roman")=$font)
ASSERT(CT Error=0)
