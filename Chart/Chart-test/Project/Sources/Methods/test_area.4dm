//%attributes = {"invisible":true}
var $area; $copy; $text : Integer
var $w; $h : Real
var $offset : Integer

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
var $checked; $available; $language : Integer
var $name : Text
// Interface language, area property 100 (extension): 0 follows 4D, 1 en, 2 ja, 3 fr, 4 de, 5 es.
CT GET AREA PROPERTY($area; 100; $language)
ASSERT($language=0)
// 0: the names follow 4D's language (ja on a Japanese system, English on CI)
CT MENU STATUS($area; $checked; 2009; $available; $name)
Case of 
	: (Substring(Get database localization(Current localization); 1; 2)="ja")
		ASSERT($name="すべてを選択")
	: (Substring(Get database localization(Current localization); 1; 2)="en")
		ASSERT($name="Select All")
End case 
CT SET AREA PROPERTY($area; 100; 2)
CT MENU STATUS($area; $checked; 2009; $available; $name)
ASSERT($name="すべてを選択")
CT SET AREA PROPERTY($area; 100; 3)
CT MENU STATUS($area; $checked; 2009; $available; $name)
ASSERT($name="Tout sélectionner")
CT SET AREA PROPERTY($area; 100; 9)
ASSERT(CT Error=52)
CT SET AREA PROPERTY($area; 100; 1)  // English for the names checked below
CT GET AREA PROPERTY($area; 100; $language)
ASSERT($language=1)
CT MENU STATUS($area; $checked; 2009; $available; $name)
ASSERT($available=0)
ASSERT($name="Select All")
CT DO COMMAND($area; 2009)
ASSERT(CT Error=4)
CT EXPERT MODE($area; 0)
CT DO COMMAND($area; 2009)
ASSERT(CT Error=0)
ASSERT(CT Count($area; 0)=2)
// Templates (Save as Template, 1006) belong to areas on forms; their location in client/server
// is the server unless area properties 0 (saving) and 1 (loading) say otherwise.
var $templateProperty : Integer
CT GET AREA PROPERTY($area; 0; $templateProperty)
ASSERT($templateProperty=1)
CT GET AREA PROPERTY($area; 1; $templateProperty)
ASSERT($templateProperty=1)
CT MENU STATUS($area; $checked; 1006; $available; $name)
ASSERT($available=0)
ASSERT($name="Save as Template")
CT DO COMMAND($area; 1006)
ASSERT(CT Error=4)
// File commands go through 4D's Select document dialog (file_commands_test drives them):
// available on any area, Export selection as only with a selection.
var $fileCodes : Collection
var $fileNames : Collection
var $f : Integer
$fileCodes:=[1002; 1003; 1004; 1013; 1015]
$fileNames:=["Open"; "Save"; "Save as"; "Import"; "Export"]
For ($f; 0; $fileCodes.length-1)
	CT MENU STATUS($area; $checked; $fileCodes[$f]; $available; $name)
	ASSERT($available=1)
	ASSERT($name=$fileNames[$f])
End for 
CT SELECT($area; 0; 0)
CT MENU STATUS($area; $checked; 1014; $available; $name)
ASSERT($available=0)
ASSERT($name="Export selection as")
// Other Size / Other Width are dialogs: an offscreen area has none.
CT MENU STATUS($area; $checked; 22006; $available; $name)
ASSERT($available=0)
ASSERT($name="Other Width")
CT DO COMMAND($area; 22006)
ASSERT(CT Error=4)
CT EVENT FILTER($area; 64+2048)
ASSERT(CT Last event($area)=0)

var $l; $t; $r; $b : Real
CT GET AREA BOUNDARY($area; 0; $l; $t; $r; $b)
ASSERT($r=800)
ASSERT($b=600)

// Printing honors 4D's print settings: a PDF file destination on macOS, or on Windows the
// current printer (Microsoft Print to PDF) with a file destination, writes the page there.
var $pdf : Text
var $print : Object
$pdf:=$folder+"ct_print.pdf"
If (Test path name($pdf)=Is a document)
	DELETE DOCUMENT($pdf)
End if
$print:=pdf_destination_set($pdf)
// Only when a PDF can be written here; otherwise CT PRINT would use a real printer.
If ($print.ok)
	CT PRINT($area; 0; 0)
	ASSERT(CT Error=0)
	ASSERT(pdf_wait($pdf)>500)
	var $head : Blob
	DOCUMENT TO BLOB($pdf; $head)
	ASSERT(BLOB to text($head; UTF8 text without length; $offset; 5)="%PDF-")
	// File > Print through CT DO COMMAND uses the same destination
	DELETE DOCUMENT($pdf)
	CT MENU STATUS($area; $checked; 1009; $available; $name)
	ASSERT($available=1)
	ASSERT($name="Print")
	CT DO COMMAND($area; 1009)
	ASSERT(CT Error=0)
	ASSERT(pdf_wait($pdf)>500)
Else
	LOG EVENT(Into system standard outputs; "CT PRINT to PDF skipped: no PDF destination available"+Char(Line feed); Information message)
End if
pdf_destination_restore($print)

// macOS: 4D's file destination (2) saves the print job to that path as a PDF, without a dialog
// (Windows covers 2 above, through Microsoft Print to PDF). The current printer is kept.
If (Not(Is Windows))
	var $destination2; $printError : Integer
	var $previous2; $file : Text
	GET PRINT OPTION(Destination option; $destination2; $previous2)
	$file:=$folder+"ct_print_file.pdf"
	If (Test path name($file)=Is a document)
		DELETE DOCUMENT($file)
	End if
	SET PRINT OPTION(Destination option; 2; $file)
	CT PRINT($area; 0; 0)
	$printError:=CT Error
	If ($printError=59)
		LOG EVENT(Into system standard outputs; "CT PRINT to a file destination skipped: no print system in this runtime"+Char(Line feed); Information message)
	Else
		ASSERT($printError=0)
		ASSERT(pdf_wait($file)>500)
		var $fileHead : Blob
		DOCUMENT TO BLOB($file; $fileHead)
		$offset:=0
		ASSERT(BLOB to text($fileHead; UTF8 text without length; $offset; 5)="%PDF-")
	End if
	SET PRINT OPTION(Destination option; $destination2; $previous2)
End if

CT DELETE OFFSCREEN AREA($copy)
CT DELETE OFFSCREEN AREA($area)
ASSERT(CT Error=0)
