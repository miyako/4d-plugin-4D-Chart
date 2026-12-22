//%attributes = {"invisible":true,"preemptive":"capable"}
// The extension chart types (docs/chart-extensions.md) through the legacy commands.
var $area; $chart; $checked; $available : Integer
var $name : Text
var $picture : Picture

$area:=CT New offscreen area

ARRAY TEXT($categories; 4)
ARRAY TEXT($series; 0)
ARRAY REAL($values; 0)
$categories{1}:="Q1"
$categories{2}:="Q2"
$categories{3}:="Q3"
$categories{4}:="Q4"

// Waterfall (10): one series of changes; two series are error 30.
ARRAY TEXT($series; 1)
$series{1}:="Profit"
ARRAY REAL($values; 4)
$values{1}:=100
$values{2}:=-30
$values{3}:=45
$values{4}:=-10
$chart:=CT Chart arrays($area; 10; 1; $categories; $series; $values)
ASSERT($chart>0)
ASSERT(CT Get chart type($area; $chart)=10)
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=3)
ASSERT($options{2}=1)  // total bar
ASSERT($options{3}=30)  // gap
$options{3}:=101
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
$options{3}:=10
$options{1}:=1  // horizontal
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
// Colours: series styles 1 increase, 2 decrease, 3 total; part 11 the connector lines.
var $pattern; $color : Integer
var $width : Real
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 300; 2; CT Index to color(6))
ASSERT(CT Error=0)
CT GET CHART FILL ATTRIBUTES($area; $chart; 8; 300; $pattern; $color)
ASSERT($color=CT Index to color(6))
CT SET CHART LINE ATTRIBUTES($area; $chart; 11; 0; 2; CT Index to color(3); 1.5)
ASSERT(CT Error=0)
CT GET CHART LINE ATTRIBUTES($area; $chart; 11; 0; $pattern; $color; $width)
ASSERT($width=1.5)
ASSERT($color=CT Index to color(3))
ASSERT(CT Get legend text($area; $chart; 3)#"")  // Total
// The legend and the total bar's label are in the area's language (property 100), exports too.
var $english; $french : Blob
CT SET AREA PROPERTY($area; 100; 1)
ASSERT(CT Get legend text($area; $chart; 1)="Increase")
ASSERT(CT Get legend text($area; $chart; 2)="Decrease")
$picture:=CT Area to picture($area; -1)
PICTURE TO BLOB($picture; $english; ".png")
CT SET AREA PROPERTY($area; 100; 3)
ASSERT(CT Get legend text($area; $chart; 1)="Hausse")
$picture:=CT Area to picture($area; -1)
PICTURE TO BLOB($picture; $french; ".png")
ASSERT(BLOB size($english)>0)
ASSERT(BLOB size($english)#BLOB size($french))
CT SET AREA PROPERTY($area; 100; 0)
ARRAY TEXT($series; 2)
$series{2}:="Other"
ARRAY REAL($values; 8)
ASSERT(CT Chart arrays($area; 10; 1; $categories; $series; $values)=-32000)
ASSERT(CT Error=30)
// A two-series chart can't become a waterfall or a bubble chart with an odd count; unchanged.
$values{1}:=5
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
CT SET CHART TYPE($area; $chart; 10)
ASSERT(CT Error=30)
ASSERT(CT Get chart type($area; $chart)=2)

// Bubble (9): Y and size series in pairs; an odd count is error 29.
ARRAY TEXT($series; 2)
$series{1}:="Y"
$series{2}:="Size"
ARRAY REAL($values; 8)
$values{1}:=10
$values{2}:=20
$values{3}:=15
$values{4}:=30
$values{5}:=1
$values{6}:=4
$values{7}:=9
$values{8}:=-4
$chart:=CT Chart arrays($area; 9; 1; $categories; $series; $values)
ASSERT($chart>0)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=2)
ASSERT($options{1}=15)
$options{1}:=0
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
$options{1}:=25
$options{2}:=1  // negative sizes hollow
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
ARRAY TEXT($series; 3)
$series{3}:="Extra"
ARRAY REAL($values; 12)
ASSERT(CT Chart arrays($area; 9; 1; $categories; $series; $values)=-32000)
ASSERT(CT Error=29)

// Stock (11): 2 to 4 series; style 0 candlestick, 1 bars, 2 high-low lines.
ARRAY TEXT($series; 4)
$series{1}:="Open"
$series{2}:="High"
$series{3}:="Low"
$series{4}:="Close"
ARRAY REAL($values; 16)
var $i : Integer
For ($i; 1; 4)
	$values{$i}:=100+$i
	$values{4+$i}:=110+$i
	$values{8+$i}:=90+$i
	$values{12+$i}:=100+($i*2)
End for
$chart:=CT Chart arrays($area; 11; 1; $categories; $series; $values)
ASSERT($chart>0)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=1)
$options{1}:=3
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
$options{1}:=2
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 200; 2; CT Index to color(4))  // down days
ASSERT(CT Error=0)
ARRAY TEXT($series; 5)
ARRAY REAL($values; 20)
ASSERT(CT Chart arrays($area; 11; 1; $categories; $series; $values)=-32000)
ASSERT(CT Error=30)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 4)
ASSERT(CT Chart arrays($area; 11; 1; $categories; $series; $values)=-32000)
ASSERT(CT Error=29)

// Histogram (12): observations per series; option 1 bins (0 Sturges), 2 cumulative, 3 percent.
ARRAY TEXT($series; 2)
$series{1}:="A"
$series{2}:="B"
ARRAY REAL($values; 8)
For ($i; 1; 8)
	$values{$i}:=$i*1.5
End for
$chart:=CT Chart arrays($area; 12; 1; $categories; $series; $values)
ASSERT($chart>0)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=3)
$options{1}:=201
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
$options{1}:=4
$options{2}:=1
$options{3}:=1
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
ARRAY INTEGER($options; 32)  // keeps elements 1-3
$options{1}:=5
$options{28}:=3  // the extension block: corner radius applies to histograms
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=40)

// Box plot (13): one box per series; part 12 is the median and whiskers.
$chart:=CT Chart arrays($area; 13; 1; $categories; $series; $values)
ASSERT($chart>0)
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=3)
ASSERT($options{1}=1)  // 1.5 x IQR whiskers
$options{3}:=2
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=52)
CT SET CHART LINE ATTRIBUTES($area; $chart; 12; 200; 2; CT Index to color(4); 2)
ASSERT(CT Error=0)
CT GET CHART LINE ATTRIBUTES($area; $chart; 12; 200; $pattern; $color; $width)
ASSERT($width=2)
CT SET CHART LINE ATTRIBUTES($area; $chart; 12; 900; 2; CT Index to color(4); 2)
ASSERT(CT Error=14)

// Heat map (14): categories x series coloured by value; option 1 scale, 2 values in cells.
$chart:=CT Chart arrays($area; 14; 1; $categories; $series; $values)
ASSERT($chart>0)
CT GET CHART OPTIONS($area; $chart; $options)
ASSERT(Size of array($options)=2)
$options{1}:=1
$options{2}:=1
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
ASSERT(CT Get legend text($area; $chart; 5)#"")  // five steps of the scale
$picture:=CT Get chart picture($area; $chart; 0; 0)
ASSERT(Picture size($picture)>0)

// Unknown type codes stay error 31 (with one series again).
ARRAY TEXT($series; 1)
ARRAY REAL($values; 4)
ASSERT(CT Chart arrays($area; 15; 1; $categories; $series; $values)=-32000)
ASSERT(CT Error=31)
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
CT SET CHART TYPE($area; $chart; 50)
ASSERT(CT Error=31)

// Menu commands 12009-12011: available when the selected chart's data fits.
CT SELECT($area; $chart; 1)
CT MENU STATUS($area; $checked; 12010; $available; $name)
ASSERT($available=1)
ASSERT($name#"")
CT MENU STATUS($area; $checked; 12009; $available; $name)
ASSERT($available=0)  // one series: no pairs
CT DO COMMAND($area; 12010)
ASSERT(CT Error=0)
ASSERT(CT Get chart type($area; $chart)=10)
CT MENU STATUS($area; $checked; 12010; $available; $name)
ASSERT($checked=1)
CT MENU STATUS($area; $checked; 12014; $available; $name)
ASSERT($available=1)
ASSERT($name#"")

// Pictures render.
$picture:=CT Get chart picture($area; $chart; 0; 0)
ASSERT(Picture size($picture)>0)

CT DELETE OFFSCREEN AREA($area)
