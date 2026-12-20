//%attributes = {"invisible":true}
// The code samples of docs/migration/README.md: each "before" (legacy CT code, unchanged) and its
// "after" (ChartKit, cs.Chart) must build the same chart. $folder, when given, receives the PNG
// images of the guide (see migration_images).
#DECLARE($folder : 4D.Folder)
var $area; $chart; $box; $label; $error : Integer
var $pattern; $color; $pattern2; $color2 : Integer
var $kit : cs.Chart.Area
var $kitChart : cs.Chart.Chart
var $message; $path : Text
var $file : 4D.File
var $before; $after : Object
var $picture : Picture

// MARK: 1. A chart from arrays
// Before
ARRAY TEXT($categories; 3)
ARRAY TEXT($series; 2)
ARRAY REAL($values; 6)  // series-major: all categories of series 1, then of series 2
$categories{1}:="Q1"
$categories{2}:="Q2"
$categories{3}:="Q3"
$series{1}:="North"
$series{2}:="South"
$values{1}:=120
$values{2}:=135
$values{3}:=150
$values{4}:=90
$values{5}:=110
$values{6}:=95
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
ASSERT(CT Error=0)

// After
$kit:=cs.Chart.Area.new()
$kitChart:=$kit.chart("column"; {categories: ["Q1"; "Q2"; "Q3"]; \
series: [{name: "North"; values: [120; 135; 150]}; {name: "South"; values: [90; 110; 95]}]})
ASSERT($kit.ok)
ASSERT($kitChart.kind=CT Get chart type($area; $chart))
$before:=migration_chart_data($area; $chart)
$after:=migration_chart_data($kit.ref; $kitChart.id)
ASSERT(JSON Stringify($before)=JSON Stringify($after))
ASSERT(migration_same_png($area; $kit))  // the same picture, byte for byte
If ($folder#Null)
	$kit.save($folder.file("01-arrays.png"))
End if

// MARK: 2. Styling: legend, title, scale, colour, value labels
// Before
CT SET LEGEND ATTRIBUTES($area; $chart; 1; 1; -1; -1; 8; 0; 0)  // shown, at the bottom
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "Sales")  // values axis, left, rotated
CT SET REAL SCALE($area; $chart; 0; 0; 0; 1; 0; 300; 50; 0)  // 0 to 300, a step of 50
$color:=CT RGB to color(0x1B1B; 0x4F4F; 0x7272)
CT SET CHART FILL ATTRIBUTES($area; $chart; 8; 100; 3; $color)  // series 1 (part 8, specifics 100)
CT SET CHART LINE ATTRIBUTES($area; $chart; 8; 100; 3; $color; -1)
CT SET VALUE ATTRIBUTES($area; $chart; 3; 1; -1; "###,##0")  // inside, at the top
ASSERT(CT Error=0)

// After
$kitChart.legend(True; "bottom").title("values"; "Sales").scale(0; 300; 50) \
.color(1; "#1B4F72").values("insideTop"; "###,##0")
ASSERT($kit.ok)
CT GET CHART FILL ATTRIBUTES($area; $chart; 8; 100; $pattern; $color)
CT GET CHART FILL ATTRIBUTES($kit.ref; $kitChart.id; 8; 100; $pattern2; $color2)
ASSERT(($color=0x001B4F72) & ($color2=$color) & ($pattern2=$pattern))
var $minAuto; $maxAuto; $majAuto; $minIncrAuto : Integer
var $minimum; $maximum; $major; $minor : Real
CT GET REAL SCALE($kit.ref; $kitChart.id; $minAuto; $maxAuto; $majAuto; $minIncrAuto; $minimum; $maximum; $major; $minor)
ASSERT(($minAuto=0) & ($maximum=300) & ($major=50))
var $titlePosition; $titleOrientation : Integer
var $title : Text
CT GET TITLE ATTRIBUTES($kit.ref; $kitChart.id; 2; $titlePosition; $titleOrientation; $title)
ASSERT(($title="Sales") & ($titlePosition=2) & ($titleOrientation=3))
ASSERT(migration_same_png($area; $kit))  // the same picture, byte for byte
If ($folder#Null)
	$kit.save($folder.file("02-styled.png"))
End if

// MARK: 3. Chart options, and the extension block
// Before: read the options, change one element, write them back
ARRAY INTEGER($options; 0)
CT GET CHART OPTIONS($area; $chart; $options)
$options{2}:=1  // column: stacked
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)
// New in this plugin (elements 21-40): the colour-blind safe palette, rounded columns
ARRAY INTEGER($options; 32)
$options{28}:=6
$options{32}:=2
CT SET CHART OPTIONS($area; $chart; $options)
ASSERT(CT Error=0)

// After
$kitChart.options({stacking: "stacked"; cornerRadius: 6; palette: "colorblind"})
ASSERT($kit.ok)
ARRAY INTEGER($options2; 0)
CT GET CHART OPTIONS($area; $chart; $options)
CT GET CHART OPTIONS($kit.ref; $kitChart.id; $options2)
ASSERT(Size of array($options2)=40)
ASSERT(($options2{2}=1) & ($options2{28}=6) & ($options2{32}=2))
ASSERT(($options{2}=$options2{2}) & ($options{28}=$options2{28}) & ($options{32}=$options2{32}))
// A colour set by code stays when the palette changes
CT GET CHART FILL ATTRIBUTES($kit.ref; $kitChart.id; 8; 100; $pattern2; $color2)
ASSERT($color2=0x001B4F72)
If ($folder#Null)
	$kit.save($folder.file("03-options.png"))
End if

// MARK: 4. Drawn objects
// Before
$box:=CT Draw rectangle($area; 300; 10; 420; 50; 6)
CT SET FILL ATTRIBUTES($area; $box; 3; CT RGB to color(0xEEEE; 0xF4F4; 0xFBFB))
CT SET LINE ATTRIBUTES($area; $box; 3; CT RGB to color(0x1F1F; 0x6F6F; 0xB4B4); 1)
$label:=CT Draw text($area; 310; 20; 410; 40; "Total: 700")
CT SET TEXT ATTRIBUTES($area; $label; CT Font number("Helvetica"); 12; 1; -1; 1)
ASSERT(CT Error=0)

// After
$kit.rectangle(300; 10; 420; 50; 6).fill("#EEF4FB").line("#1F6FB4"; 1)
$kit.text("Total: 700"; 310; 20; 410; 40).font("Helvetica"; 12; ["bold"]; Null; "center")
ASSERT($kit.ok)
ASSERT($kit.count()=CT Count($area; -1))

// MARK: 5. Errors
// Before: CT Error after the calls that matter
$chart:=CT Chart arrays($area; 0; 1; $categories; $series; $values)  // 0 is not a chart type
$error:=CT Error($message)
ASSERT($error=31)

// After: failures collect in .errors; check .ok once
$kit.chart(0; {categories: ["Q1"]; series: [{name: "North"; values: [1]}]})
ASSERT(Not($kit.ok))
ASSERT($kit.errors[0].code=31)
ASSERT($kit.errors[0].command="CT Chart arrays")
$kit.errors.clear()

// MARK: 6. Documents, export and pictures
// Before
$path:=Temporary folder+"migration.4dct"
CT SAVE DOCUMENT($area; $path; ""; -1)  // the native document
CT SAVE DOCUMENT($area; Temporary folder+"migration.pdf"; "PDF"; -1)
$picture:=CT Area to picture($area; -1)  // PNG, the document embedded
ASSERT(CT Error=0)
ASSERT(Picture size($picture)>0)

// After
$file:=Folder(Temporary folder; fk platform path).file("migration-kit.4dct")
$kit.save($file)
$kit.save(Folder(Temporary folder; fk platform path).file("migration-kit.pdf"))
$kit.save(Folder(Temporary folder; fk platform path).file("migration-kit.svg"))
$picture:=$kit.picture()
var $blob : 4D.Blob
$blob:=$kit.toBlob("PDF")
ASSERT($kit.ok)
ASSERT($blob.size>0)
// Open it again, in a new area
var $copy : cs.Chart.Area
$copy:=cs.Chart.Area.new()
$copy.open($file)
ASSERT($copy.ok & ($copy.count()=$kit.count()))
// Any command still works on .ref: a picture back into an area
$copy.clear()
CT PICTURE TO AREA($copy.ref; $picture)
ASSERT(CT Error=0)
ASSERT($copy.count()=$kit.count())
$copy.close()
$file.delete()

CT DELETE OFFSCREEN AREA($area)
$kit.close()
ASSERT($kit.ref=0)

// MARK: 7. Charts from records (needs a data file: a second tool4d, as test_merge)
var $data; $output : Text
$data:=Temporary folder+"ct_migration_"+String(Random)+".4DD"
$output:=tool4d_run("test_migration_records"; "--opening-mode interpreted --create-data \"--data="+(Is macOS ? Convert path system to POSIX($data) : $data)+"\"")
If (Position("PASS"; $output)=0)
	LOG EVENT(Into system standard outputs; "migration records run:"+Char(Line feed)+$output+Char(Line feed); Error message)
End if 
ASSERT(Position("PASS"; $output)>0)
