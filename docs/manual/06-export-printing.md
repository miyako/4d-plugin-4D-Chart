# Export and printing

![](images/art/export-printing.webp)

A document can leave the plugin as a file, a picture or a printed page. Exports are drawn by
Skia: PDF and SVG are vector, PNG and JPEG are rendered at twice the document's resolution.

## Files

`CT SAVE DOCUMENT(area; path; type; scope)` writes a file. The type chooses the format, the
scope what is drawn:

| Type | File |
|---|---|
| `""` or `"4DCT"` | The native document (JSON), which `CT OPEN DOCUMENT` reads back. |
| `"PNG"` | A picture with the document inside, so it can also be opened as a document. |
| `"JPEG"` | A picture. |
| `"PDF"` | A vector PDF page. |
| `"SVG"` | A vector drawing with the document inside. |

| Scope | Drawn |
|---|---|
| -2 | The whole document with its settings (native format). |
| -1 | All objects, with the default document settings (in a native document). |
| 0 | The selected objects (with type `""`: the whole document, as -2). |
| an object ID | That object. |

Pictures are cropped to the objects drawn. Paths are system paths: use `.platformPath` of a
`4D.File`.

<!-- BEGIN sample manual_export -->
<a id="sample-export"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart; $note : Integer
var $picture : Picture
ARRAY TEXT($categories; 3)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 3)
$categories{1}:="Mon"
$categories{2}:="Tue"
$categories{3}:="Wed"
$series{1}:="Tickets"
$values{1}:=42
$values{2}:=37
$values{3}:=51
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
$note:=CT Draw text($area; 10; 420; 400; 440; "Source: help desk")
CT SAVE DOCUMENT($area; $folder.file("tickets.png").platformPath; "PNG"; -1)  // every object
CT SAVE DOCUMENT($area; $folder.file("tickets.jpg").platformPath; "JPEG"; -1)
CT SAVE DOCUMENT($area; $folder.file("tickets.pdf").platformPath; "PDF"; -1)  // vector
CT SAVE DOCUMENT($area; $folder.file("tickets.svg").platformPath; "SVG"; -1)  // vector
CT SAVE DOCUMENT($area; $folder.file("chart-only.svg").platformPath; "SVG"; $chart)  // one object
CT SELECT($area; $note; 1)
CT SAVE DOCUMENT($area; $folder.file("note.png").platformPath; "PNG"; 0)  // the selected objects
$picture:=CT Area to picture($area; -1)  // a PNG picture, for a picture field or variable
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

In the editor, File > Export... and Export selection as... ask for a file name and choose the
format by its extension.

## Pictures

- `CT Area to picture(area; scope)` returns a PNG picture with the document inside, for a
  picture variable, a picture field or a web page.
- `CT PICTURE TO AREA(area; picture)` turns such a picture back into a document; any other
  picture replaces the area's objects with one picture object.
- `CT Place picture` adds a picture object at a position.
- `CT PICTURE TO CLIPBOARD` and `CT Clipboard to picture` exchange pictures with the system
  clipboard (PNG; the clipboard may also hold TIFF or PDF).

## Printing

`CT PRINT(area; cancellable; printDialog)` prints the document page:

- **Where it goes.** To 4D's current printer (`SET CURRENT PRINTER`), with the system print
  dialog when `printDialog` is 1. With 4D's file destination
  (`SET PRINT OPTION(Destination option; 2; path)`), the output is written to that file without
  a dialog: a PDF on macOS, and the printer's output on Windows (a PDF with Microsoft Print to
  PDF). With the PDF file destination (3, macOS only), the PDF is written directly.
- **The page.** Without Page Setup, the page is the document, oriented like it. After
  File > Page Setup (`CT DO COMMAND(area; 1008)`), the page is the whole sheet at 100 %, with
  the document placed at the margins.
- **Quality.** On macOS the page is printed as a vector PDF; on Windows at the printer's
  resolution.
- **Errors.** 20 when the user cancels, 59 when no printer is available.

<!-- BEGIN sample manual_print -->
<a id="sample-print"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart : Integer
var $destination : Integer
var $previous : Text
ARRAY TEXT($categories; 2)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 2)
$categories{1}:="Plan"
$categories{2}:="Actual"
$series{1}:="Budget"
$values{1}:=100
$values{2}:=92
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
GET PRINT OPTION(Destination option; $destination; $previous)
SET PRINT OPTION(Destination option; 3; $folder.file("budget-print.pdf").platformPath)  // a PDF file (macOS)
CT PRINT($area; 0; 0)  // not cancellable, no print dialog
SET PRINT OPTION(Destination option; $destination; $previous)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

`CT PRINT MERGE` prints one page per record ([Print merge](05-data.md#print-merge)).

### Printing a form that contains a chart area

When 4D prints a form with a chart area (`PRINT FORM`, `PRINT RECORD`, a report), the area draws
its document without the menus and tools, as a raster of at least 300 dpi. Fill the area in the
form method, for example in the On Printing Detail event.

On Windows, 4D prints with Direct2D by default, which leaves plugin areas blank. Turn on the GDI
printing layer before printing a form that contains a chart area:

```4d
SET PRINT OPTION(Legacy printing layer option; 1)
```

## Charts in preemptive processes

Commands that work on documents are thread-safe, so a preemptive worker can build and export
charts in an offscreen area, for example to serve dashboard images. Give the method the
"Can be run in preemptive processes" property:

<!-- BEGIN sample manual_preemptive_job -->
<a id="sample-preemptive-job"></a>

```4d
// A method with the "Can be run in preemptive processes" property
#DECLARE($values : Collection) : Picture
var $area; $chart; $i : Integer
var $picture : Picture
ARRAY TEXT($categories; $values.length)
ARRAY TEXT($series; 1)
ARRAY REAL($data; $values.length)
For ($i; 1; $values.length)
	$categories{$i}:=String($i)
	$data{$i}:=$values[$i-1]
End for
$series{1}:="Load"
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 4; 1; $categories; $series; $data)
$picture:=CT Area to picture($area; -1)  // PNG, thread-safe
CT DELETE OFFSCREEN AREA($area)
return $picture
```
<!-- END sample -->

Each area has its own lock, so several processes can each work on their own area at the same
time. `CT Area to picture` gives the chart as a PNG picture there; write it to a file or a blob
with 4D's picture commands. The commands that need records, fields, files chosen through the
document commands, printing, the clipboard or the interface must run in a cooperative process:
among them `CT Chart selection`, `CT Chart data`, `CT UPDATE CHART`, `CT OPEN DOCUMENT`,
`CT SAVE DOCUMENT`, `CT PRINT` and `CT PRINT MERGE` (the command reference marks each one).
The compiler refuses them in a method that can run preemptively.
