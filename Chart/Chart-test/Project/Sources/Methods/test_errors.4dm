//%attributes = {"invisible":true,"preemptive":"capable"}
var $message : Text
var $id : Integer

// Invalid area reference
$id:=CT Draw oval(999999; 0; 0; 10; 10)
ASSERT($id=-32000)
ASSERT(CT Error($message)=1)
ASSERT($message="Invalid 4D Chart area reference.")

var $area : Integer
$area:=CT New offscreen area
ASSERT(CT Error=0)

// Invalid object ID and scope
var $l; $t; $r; $b : Real
CT GET BOUNDARY($area; 12345; $l; $t; $r; $b)
ASSERT(CT Error=12)
ASSERT($l=-32000)
ASSERT(CT Get ID($area; -1; 1)=-32000)
ASSERT(CT Error=14)

// Chart errors
ARRAY TEXT($cat; 0)
ARRAY TEXT($ser; 1)
ARRAY REAL($val; 0)
$ser{1}:="S"
ASSERT(CT Chart arrays($area; 2; 1; $cat; $ser; $val)=-32000)
ASSERT(CT Error=27)
ARRAY TEXT($cat; 1)
ARRAY REAL($val; 1)
$cat{1}:="C"
ASSERT(CT Chart arrays($area; 77; 1; $cat; $ser; $val)=-32000)
ASSERT(CT Error=31)
ASSERT(CT Chart arrays($area; 2; 9; $cat; $ser; $val)=-32000)
ASSERT(CT Error=32)

// Colors
ASSERT(CT RGB to color(70000; 0; 0)=-32000)
ASSERT(CT Error=41)
ASSERT(CT Index to color(0)=-32000)
ASSERT(CT Error=43)

// Display items and printing
ASSERT(CT Get display($area; 4)=0)
ASSERT(CT Error=62)
CT PRINT($area; 0; 0)
ASSERT(CT Error=59)

CT DELETE OFFSCREEN AREA($area)
CT DELETE OFFSCREEN AREA($area)
ASSERT(CT Error=1)
