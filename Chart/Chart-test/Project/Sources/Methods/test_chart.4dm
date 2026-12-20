//%attributes = {"invisible":true,"preemptive":"capable"}
var $area; $chart : Integer

$area:=CT New offscreen area

// Lang Ref example data: values are series-major
ARRAY TEXT($categories; 2)
ARRAY LONGINT($series; 3)
ARRAY REAL($values; 6)
$categories{1}:="Sunnyoaks"
$categories{2}:="Valley"
$series{1}:=1990
$series{2}:=1992
$series{3}:=1994
$values{1}:=1000
$values{2}:=600
$values{3}:=1250
$values{4}:=975
$values{5}:=800
$values{6}:=1100

$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
ASSERT($chart>0)
ASSERT(CT Get object type($area; $chart)=5)
ASSERT(CT Get chart type($area; $chart)=2)
ASSERT(CT Get legend text($area; $chart; 2)="1992")
CT SET LEGEND TEXT($area; $chart; 2; "Year 1992")
ASSERT(CT Get legend text($area; $chart; 2)="Year 1992")

// Part attributes
var $pattern; $color; $font; $size; $style : Integer
var $width : Real
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 200; 3; CT Index to color(10))
CT GET CHART FILL ATTRIBUTES($area; $chart; 8; 200; $pattern; $color)
ASSERT($pattern=3)
ASSERT($color=CT Index to color(10))
CT SET CHART LINE ATTRIBUTES($area; $chart; 3; 2; 3; CT Index to color(4); 2)
CT GET CHART LINE ATTRIBUTES($area; $chart; 3; 2; $pattern; $color; $width)
ASSERT($width=2)
CT SET CHART TEXT ATTRIBUTES($area; $chart; 5; 2; CT Font number("Helvetica"); 14; 1; -1)
CT GET CHART TEXT ATTRIBUTES($area; $chart; 5; 2; $font; $size; $style; $color)
ASSERT($size=14)
ASSERT($style=1)

// Titles, labels, values, legend, axis, grid
var $position; $orientation; $display : Integer
var $title; $format : Text
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Expense (in dollars)")
CT GET TITLE ATTRIBUTES($area; $chart; 2; $position; $orientation; $title)
ASSERT($position=2)
ASSERT($orientation=3)
ASSERT($title="Expense (in dollars)")
CT SET LABEL ATTRIBUTES($area; $chart; 2; 3; 0; "$###,##0")
CT GET LABEL ATTRIBUTES($area; $chart; 2; $position; $orientation; $format)
ASSERT($format="$###,##0")
// frequency (optional 7th parameter, 4D v11 documentation): category and series axes only
var $frequency : Integer
CT GET LABEL ATTRIBUTES($area; $chart; 2; $position; $orientation; $format; $frequency)
ASSERT($frequency=-32000)  // the values axis has no frequency
CT GET LABEL ATTRIBUTES($area; $chart; 0; $position; $orientation; $format; $frequency)
ASSERT($frequency=1)
CT SET LABEL ATTRIBUTES($area; $chart; 0; 1; 4; ""; 3)  // top, staggered, one label in 3
CT GET LABEL ATTRIBUTES($area; $chart; 0; $position; $orientation; $format; $frequency)
ASSERT($position=1)
ASSERT($orientation=4)
ASSERT($frequency=3)
CT SET LABEL ATTRIBUTES($area; $chart; 0; -1; 5; ""; -1)  // wrap around, automatic frequency
CT GET LABEL ATTRIBUTES($area; $chart; 0; $position; $orientation; $format; $frequency)
ASSERT($position=1)
ASSERT($orientation=5)
ASSERT($frequency=-1)
CT SET LABEL ATTRIBUTES($area; $chart; 0; 3; 0; "")  // frequency omitted: reads as 0, the default 1
CT GET LABEL ATTRIBUTES($area; $chart; 0; $position; $orientation; $format; $frequency)
ASSERT($frequency=1)
CT SET VALUE ATTRIBUTES($area; $chart; 1; 1; 0; "###0")
CT GET VALUE ATTRIBUTES($area; $chart; $position; $display; $orientation; $format)
ASSERT($position=1)
ASSERT($format="###0")
var $reverseO; $reverseK; $location; $h; $v : Integer
CT SET LEGEND ATTRIBUTES($area; $chart; 1; 0; 0; 0; 8; 0; 0)
CT GET LEGEND ATTRIBUTES($area; $chart; $display; $orientation; $reverseO; $reverseK; $location; $h; $v)
ASSERT($location=8)
ASSERT($orientation=0)
var $minor; $major; $reverse : Integer
var $loc : Real
CT SET AXIS ATTRIBUTES($area; $chart; 0; 0; 3; 0; 1)
CT GET AXIS ATTRIBUTES($area; $chart; 0; $minor; $major; $loc; $reverse)
ASSERT($major=3)
ASSERT($reverse=1)
CT SHOW GRID LINES($area; $chart; 2; 1; 1)

// Scales
var $minA; $maxA; $majA; $minIA : Integer
var $min; $max; $majI; $minI : Real
CT SET REAL SCALE($area; $chart; 0; 0; 0; 0; 0; 3000; 500; 100)
CT GET REAL SCALE($area; $chart; $minA; $maxA; $majA; $minIA; $min; $max; $majI; $minI)
ASSERT($minA=0)
ASSERT($max=3000)
ASSERT($majI=500)
CT SET X REAL SCALE($area; $chart; 0; 0; 0; 0; -100; 300; 100; 20)
CT GET X REAL SCALE($area; $chart; $minA; $maxA; $majA; $minIA; $min; $max; $majI; $minI)
ASSERT($min=-100)
var $dmin; $dmax : Date
var $mt; $mi; $nt; $ni : Integer
CT SET DATE SCALE($area; $chart; 0; 0; 0; 0; !1990-01-01!; !1995-12-30!; 4; 1; 3; 1)
CT GET DATE SCALE($area; $chart; $minA; $maxA; $majA; $minIA; $dmin; $dmax; $mt; $mi; $nt; $ni)
ASSERT($dmin=!1990-01-01!)
ASSERT($dmax=!1995-12-30!)
ASSERT($mt=4)

// Depth (2D) and 3D view
var $dh; $dv : Integer
CT SET DEPTH($area; $chart; 8; 6)
CT GET DEPTH($area; $chart; $dh; $dv)
ASSERT($dh=8)
ASSERT($dv=6)
CT SET CHART TYPE($area; $chart; 100)
ASSERT(CT Get chart type($area; $chart)=100)
var $rot; $elev : Real
CT SET 3D VIEW($area; $chart; 45; 30)
CT GET 3D VIEW($area; $chart; $rot; $elev)
ASSERT($rot=45)
ASSERT($elev=30)
// Rotation 0-360 (an extension of the legacy 0-90); elevation stays 0-90.
CT SET 3D VIEW($area; $chart; 250; 60)
ASSERT(CT Error=0)
CT GET 3D VIEW($area; $chart; $rot; $elev)
ASSERT(($rot=250) & ($elev=60))
CT SET 3D VIEW($area; $chart; 361; 60)
ASSERT(CT Error=66)
CT SET 3D VIEW($area; $chart; 90; 91)
ASSERT(CT Error=66)
CT GET 3D VIEW($area; $chart; $rot; $elev)
ASSERT(($rot=250) & ($elev=60))
CT SET 3D VIEW($area; $chart; 45; 30)
// Element 33: 3D lighting (0 legacy shades, 1 lit by angle)
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=5)
ARRAY INTEGER($options; 33)
$options{33}:=1
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT((Size of array($options)=40) & ($options{33}=1) & ($options{3}=70))
$options{33}:=2
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
// Elements 34-39: perspective, column shape, surface colours, smoothing, surface extras, shadow
$options{33}:=0
$options{34}:=1
$options{35}:=1
$options{36}:=1
$options{37}:=3
$options{38}:=7
$options{39}:=1
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
ARRAY INTEGER($check; 0)
CT GET CHART OPTIONS($area; $chart; $check)
ASSERT(($check{34}=1) & ($check{35}=1) & ($check{36}=1) & ($check{37}=3) & ($check{38}=7) & ($check{39}=1))
var $shot : Picture
var $i : Integer
$shot:=CT Area to picture($area; -2)  // lays out with every option set
ASSERT(Picture size($shot)>0)
CT SET CHART TYPE($area; $chart; 103)
$shot:=CT Area to picture($area; -2)
ASSERT(Picture size($shot)>0)
CT SET CHART TYPE($area; $chart; 100)
$options{35}:=4
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
$options{35}:=1
$options{38}:=8
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
For ($i; 34; 39)
	$options{$i}:=0
End for 
CT SET CHART OPTIONS($area; $chart; $options)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=5)

// Options
ARRAY INTEGER($options; 0)
CT SET CHART TYPE($area; $chart; 2)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=4)
$options{4}:=10
CT SET CHART OPTIONS($area; $chart; $options)
ARRAY INTEGER($check; 0)
CT GET CHART OPTIONS($area; $chart; $check)
ASSERT($check{4}=10)
// Extension block (elements 21-40, docs/chart-extensions.md): element 32 is the colour palette.
var $seriesColor; $palette2Color : Integer
CT GET CHART FILL ATTRIBUTES($area; $chart; 8; 100; $pattern; $seriesColor)
ARRAY INTEGER($options; 32)
$options{4}:=10
$options{32}:=2  // colour-blind safe palette
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
CT GET CHART OPTIONS($area; $chart; $check)
ASSERT(Size of array($check)=40)
ASSERT($check{32}=2)
ASSERT($check{4}=10)
CT GET CHART FILL ATTRIBUTES($area; $chart; 8; 100; $pattern; $palette2Color)
ASSERT($palette2Color=CT RGB to color(0xE6*257; 0x9F*257; 0))  // first Okabe-Ito colour
$options{32}:=9
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
$options{32}:=0  // back to the default palette and the legacy length
CT SET CHART OPTIONS($area; $chart; $options)
CT GET CHART OPTIONS($area; $chart; $check)
ASSERT(Size of array($check)=4)
CT GET CHART FILL ATTRIBUTES($area; $chart; 8; 100; $pattern; $palette2Color)
ASSERT($palette2Color=$seriesColor)
// Phase 2 options: log scale, line shape, markers, trend lines and their part (10)
ARRAY INTEGER($options; 0)
ARRAY INTEGER($options; 32)
$options{21}:=1
$options{23}:=1
$options{24}:=4
$options{25}:=2
$options{26}:=2
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
CT GET CHART OPTIONS($area; $chart; $check)
ASSERT(Size of array($check)=40)
ASSERT($check{21}=1)
ASSERT($check{26}=2)
var $trendPattern; $trendColor : Integer
var $trendWidth : Real
CT SET CHART LINE ATTRIBUTES($area; $chart; 10; 100; 3; CT Index to color(5); 2.5)
ASSERT(CT Error=0)
CT GET CHART LINE ATTRIBUTES($area; $chart; 10; 100; $trendPattern; $trendColor; $trendWidth)
ASSERT($trendPattern=3)
ASSERT($trendWidth=2.5)
$options{24}:=6  // out of range
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
// Gradient fills (pattern codes 100-103)
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 100; 101; CT Index to color(5))
CT GET CHART FILL ATTRIBUTES($area; $chart; 8; 100; $pattern; $color)
ASSERT($pattern=101)
// Phase 3: the second values axis is axis 3 in the axis commands (options 30-31 assign series)
ARRAY INTEGER($options; 0)
ARRAY INTEGER($options; 32)
$options{30}:=2  // series 2 on the second axis
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
CT SET TITLE ATTRIBUTES($area; $chart; 3; 4; 2; "Second axis")
ASSERT(CT Error=0)
CT GET TITLE ATTRIBUTES($area; $chart; 3; $position; $orientation; $title)
ASSERT($title="Second axis")
CT GET LABEL ATTRIBUTES($area; $chart; 3; $position; $orientation; $format; $frequency)
ASSERT($position=4)  // labels on the right by default
ASSERT($frequency=-32000)  // a values axis
CT SHOW GRID LINES($area; $chart; 3; 1; 1)
ASSERT(CT Error=0)
CT SET CHART LINE ATTRIBUTES($area; $chart; 3; 3; 3; CT Index to color(5); 2)
ASSERT(CT Error=0)
CT SET TITLE ATTRIBUTES($area; $chart; 4; 4; 2; "No such axis")
ASSERT(CT Error=47)

// Pie explode, tips, coordinates, picture
CT SET CHART TYPE($area; $chart; 6)
CT EXPLODE PIE($area; $chart; 1; 20)
ASSERT(CT Error=0)
CT SET TIPS ATTRIBUTES($area; $chart; 1; 1; 1; 1; "#"; "#"; "")
var $ta; $tt; $ts; $tc : Integer
var $tf; $tx; $tm : Text
CT GET TIPS ATTRIBUTES($area; $chart; $ta; $tt; $ts; $tc; $tf; $tx; $tm)
ASSERT($tc=1)
var $cl; $ct; $cr; $cb : Integer
CT SET CHART COORDINATES($area; $chart; 40; 40; 300; 300)
CT GET CHART COORDINATES($area; $chart; $cl; $ct; $cr; $cb)
ASSERT($cl=40)
ASSERT($cr=300)

var $picture : Picture
var $pw; $ph : Integer
$picture:=CT Get chart picture($area; $chart; 8; 100)
PICTURE PROPERTIES($picture; $pw; $ph)
ASSERT($pw>0)

// All chart types render
var $type : Integer
For each ($type; [1; 2; 3; 4; 5; 6; 7; 8; 100; 101; 102; 103; 104; 105])
	CT SET CHART TYPE($area; $chart; $type)
	ASSERT(CT Get chart type($area; $chart)=$type)
	$picture:=CT Area to picture($area; $chart)
	PICTURE PROPERTIES($picture; $pw; $ph)
	ASSERT($pw>0)
End for each

CT DELETE OFFSCREEN AREA($area)
ASSERT(CT Error=0)
