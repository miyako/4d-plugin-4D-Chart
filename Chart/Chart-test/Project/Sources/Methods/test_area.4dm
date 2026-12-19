//%attributes = {"invisible":true}
var $area; $copy; $text : Integer
var $w; $h : Real

$area:=CT New offscreen area
CT SET DOCUMENT SIZE($area; 800; 600)
CT GET DOCUMENT SIZE($area; $w; $h)
ASSERT($w=800)
ASSERT($h=600)

ARRAY TEXT($cat; 3)
ARRAY TEXT($ser; 1)
ARRAY REAL($val; 3)
$cat{1}:="A"
$cat{2}:="B"
$cat{3}:="C"
$ser{1}:="Sales"
$val{1}:=1
$val{2}:=3
$val{3}:=2
var $chart : Integer
$chart:=CT Chart arrays($area; 4; 1; $cat; $ser; $val)
$text:=CT Draw text($area; 10; 520; 300; 560; "Report")

// Picture round trip keeps the native document
var $picture : Picture
var $pw; $ph : Integer
$picture:=CT Area to picture($area; -2)
PICTURE PROPERTIES($picture; $pw; $ph)
ASSERT($pw>0)
ARRAY TEXT($codecs; 0)
GET PICTURE FORMATS($picture; $codecs)
ASSERT(Find in array($codecs; ".png")>0)
$copy:=CT New offscreen area
CT PICTURE TO AREA($copy; $picture)
ASSERT(CT Error=0)
ASSERT(CT Count($copy; -1)=2)
ASSERT(CT Get chart type($copy; CT Get ID($copy; -1; 1))=4)

// Area to area appends objects
CT AREA TO AREA($area; $copy; 2)
ASSERT(CT Count($copy; -1)=4)
CT NEW DOCUMENT($copy)
ASSERT(CT Count($copy; -1)=0)

// Documents on disk: native, PNG, JPEG, PDF, SVG
var $folder; $path : Text
$folder:=Temporary folder
$path:=$folder+"ct_test.4dct"
CT SAVE DOCUMENT($area; $path; ""; -2)
ASSERT(CT Error=0)
ASSERT(Test path name($path)=Is a document)
CT OPEN DOCUMENT($copy; $path; 0)
ASSERT(CT Error=0)
ASSERT(CT Count($copy; -1)=2)
CT OPEN DOCUMENT($copy; $path; 1)
ASSERT(CT Count($copy; -1)=4)
var $format : Text
For each ($format; ["PNG"; "JPEG"; "PDF"; "SVG"])
	$path:=$folder+"ct_test."+Lowercase($format)
	CT SAVE DOCUMENT($area; $path; $format; -1)
	ASSERT(CT Error=0)
	ASSERT(Test path name($path)=Is a document)
	ASSERT(Get document size($path)>100)
End for each
CT OPEN DOCUMENT($copy; $folder+"ct_test.svg"; 0)
ASSERT(CT Error=0)
ASSERT(CT Count($copy; -1)=2)

// Display, properties, expert mode, event filter
ASSERT(CT Get display($area; 1)=1)
CT SET DISPLAY($area; 1; 0)
ASSERT(CT Get display($area; 1)=0)
CT SET DISPLAY($area; 1; 2)
ASSERT(CT Get display($area; 1)=1)
var $po; $ca; $ht; $sa : Integer
CT SET PROPERTIES($area; 1; 0; -1; 0)
CT GET PROPERTIES($area; $po; $ca; $ht; $sa)
ASSERT($po=1)
ASSERT($ca=0)
ASSERT($sa=0)
var $mode : Integer
CT EXPERT COMMAND($area; 2009; 1)
CT EXPERT MODE($area; 1)
$mode:=-1
CT EXPERT MODE($area; $mode)
ASSERT($mode=1)
var $checked; $available : Integer
var $name : Text
CT MENU STATUS($area; $checked; 2009; $available; $name)
ASSERT($available=0)
ASSERT($name="Select All")
CT DO COMMAND($area; 2009)
ASSERT(CT Error=4)
CT EXPERT MODE($area; 0)
CT DO COMMAND($area; 2009)
ASSERT(CT Error=0)
ASSERT(CT Count($area; 0)=2)
CT EVENT FILTER($area; 64+2048)
ASSERT(CT Last event($area)=0)

var $l; $t; $r; $b : Real
CT GET AREA BOUNDARY($area; 0; $l; $t; $r; $b)
ASSERT($r=800)
ASSERT($b=600)

// Printing is not implemented yet (not thread-safe, so not in the preemptive test_errors)
CT PRINT($area; 0; 0)
ASSERT(CT Error=59)

CT DELETE OFFSCREEN AREA($copy)
CT DELETE OFFSCREEN AREA($area)
ASSERT(CT Error=0)
