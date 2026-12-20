# Concepts

![](images/art/concepts.webp)

Every `CT` command works on the same few things: an **area**, the **document** it shows, and the
**objects** in that document, of which **charts** are one kind. This chapter explains them, and
the conventions the commands share: scopes, units, colours and errors.

![An area (the frame) shows one document (the page), which holds objects: text, shapes and charts](images/diagrams/area-document-objects.webp)

## Areas

An area is where a document lives. There are two kinds:

| | Area on a form | Offscreen area |
|---|---|---|
| Made by | a Plug-in Area of kind **4D Chart** (`%Chart`) on a form | `CT New offscreen area` |
| Reference | the area's form variable | the value `CT New offscreen area` returns |
| Shown | yes, with menus, tools and dialog panels | never |
| Ends | when the form closes | `CT DELETE OFFSCREEN AREA` |
| Processes | the form's process | any process, preemptive ones included |

![On a form, users edit the chart; offscreen, code makes charts with no window, for files, pictures and printing](images/diagrams/form-and-offscreen.webp)

Both kinds hold the same document and take the same commands, so code that builds a chart works
in either. Commands that need a user interface (the dialog panels opened by `CT DO COMMAND`,
`CT PRINT MERGE` with table 0, Save as Template, Go to Full Window) give error 4 in an
offscreen area.

Area **-1** is the *default area*: it holds no objects, but its settings (display items,
properties, area properties such as the interface language, and the default text, line and
fill attributes) are copied into every area created after you change them. Commands that set
area settings accept -1; the command reference says which.

## The document

An area shows one document: a page with its size, settings and objects.

- **Size and units.** Positions and sizes are in **points** (1/72 inch), from the top-left
  corner of the page, x to the right and y downward. A new document is 588 × 768 points; it can
  be up to 3500 points in each direction (`CT SET DOCUMENT SIZE`, error 51 beyond). After
  File > Page Setup, the document takes the size of the paper's printable area.
- **Settings.** What an area on a form displays (`CT SET DISPLAY`), whether users can edit it
  (`CT SET ENTERABLE`), its alerts (`CT SET PROPERTIES`), its interface language
  (`CT SET AREA PROPERTY`) and the default attributes of new objects are part of the document.
- **Files.** The native format is a versioned JSON file (`.4dct`), written by
  `CT SAVE DOCUMENT` with type `""` and read by `CT OPEN DOCUMENT`. PNG and SVG files the plugin
  writes carry the document inside them, so they can be opened again as documents too.
  Documents and templates of the legacy plugin cannot be opened.

<!-- BEGIN sample manual_documents -->
<a id="sample-documents"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $copy; $chart : Integer
var $picture : Picture
ARRAY TEXT($categories; 2)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 2)
$categories{1}:="Yes"
$categories{2}:="No"
$series{1}:="Votes"
$values{1}:=64
$values{2}:=36
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 6; 1; $categories; $series; $values)  // 6: pie chart
// The native document: a versioned JSON file, reopened with every object editable
CT SAVE DOCUMENT($area; $folder.file("votes.4dct").platformPath; ""; -2)
$copy:=CT New offscreen area
CT OPEN DOCUMENT($copy; $folder.file("votes.4dct").platformPath; 0)
// A picture: PNG with the document inside, which CT PICTURE TO AREA turns back into objects
$picture:=CT Area to picture($area; -1)
CT NEW DOCUMENT($copy)
CT PICTURE TO AREA($copy; $picture)
CT DELETE OFFSCREEN AREA($copy)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

`CT NEW DOCUMENT` empties an area. `CT AREA TO AREA` copies settings, objects or both from one
area to another.

## Objects

A document holds objects, drawn in order from back to front. Each has an **object ID**, a
number unique in its document, returned by the command that makes it; you pass it to other
commands to change that object.

| Type code | Object | Made by |
|---|---|---|
| 1 | Text | `CT Draw text`, the Text tool |
| 3 | Picture | `CT Place picture`, `CT PICTURE TO AREA` with a picture the plugin did not make |
| 5 | Chart | `CT Chart arrays`, `CT Chart selection`, `CT Chart data`, Chart > New chart |
| 6 | Rectangle (rounded or not) | `CT Draw rectangle`, the Rect and Round tools |
| 7 | Polygon | `CT Array to polygon`, the Polygon tool |
| 8 | Oval | `CT Draw oval`, the Oval tool |
| 10 | Line | `CT Draw line`, the Line tool |
| 11 | Group | Arrange > Group |

`CT Get object type` returns these codes. Text, rectangles, ovals and polygons have a fill and
a line; lines have a line and arrowheads; text objects have a font, size, style, colour and
justification, and can mix styles character by character (see
[Text](03-editor.md#text-objects-and-character-styles)). An object can also carry a *refnum*, a
number of your own (`CT SET REFNUM`, `CT Get refnum`), for example to find "the total box" again.

<!-- BEGIN sample manual_objects -->
<a id="sample-objects"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $title; $box; $badge; $arrow : Integer
$area:=CT New offscreen area
CT SET DOCUMENT SIZE($area; 400; 200)
$title:=CT Draw text($area; 20; 20; 380; 50; "Objects in a document")
$box:=CT Draw rectangle($area; 20; 70; 180; 170; 10)  // corner radius 10 points
$badge:=CT Draw oval($area; 240; 70; 380; 170)
$arrow:=CT Draw line($area; 185; 120; 235; 120; 2)  // 2: arrowhead at the end
CT SET TEXT ATTRIBUTES($area; $title; CT Font number("Helvetica"); 20; 1; CT RGB to color(0x1F*257; 0x6F*257; 0xB4*257); 1)
CT SET FILL ATTRIBUTES($area; $box; 3; CT RGB to color(0xEE*257; 0xF4*257; 0xFB*257))  // 3: solid
CT SET FILL ATTRIBUTES($area; $badge; 100; CT RGB to color(0x2E*257; 0x9E*257; 0x47*257))  // 100: vertical gradient
CT SET LINE ATTRIBUTES($area; $arrow; 3; CT Index to color(256); 2)  // solid, black, 2 points
CT SAVE DOCUMENT($area; $folder.file("objects.png").platformPath; "PNG"; -1)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

![Objects drawn by the sample](images/charts/objects.png)

## Charts

A chart is an object like the others: you can move, size, select, copy and delete it. Inside, it
has **data** and **parts**.

- **Data.** Categories (shown along the category axis), series (one colour each, listed in the
  legend) and one value per category and series. Values are stored series after series:
  with *c* categories, element (*s* − 1) × *c* + *k* of a values array is series *s*, category *k*.
- **Type and options.** One of 14 types (2D and 3D), and an options array whose meaning depends
  on the type, plus extension options that are the same for every type
  ([Charts](04-chart-types.md)).
- **Parts.** The plot area, legend, axes, axis labels, axis titles, grid lines, series, value
  labels, trend lines and pie leader lines. Each part type has a number, and the chart attribute
  commands (`CT SET CHART FILL ATTRIBUTES` and the others) take a part type and a
  *part specifics* value that says which axis or series
  ([chart parts](04-chart-types.md#chart-parts)).

A chart made from arrays keeps its data. A chart made from records also remembers its table and
fields, so `CT UPDATE CHART` can read the records again ([Working with data](05-data.md)).

## Scopes

Most object commands take a **scope** that says which objects they act on:

| Scope | Objects |
|---|---|
| a positive number | the object with that ID |
| 0 | the selected objects |
| -1 | all the objects of the document |
| -2 | the defaults new objects take (attribute commands), or the whole document with its settings (`CT SAVE DOCUMENT`, `CT Area to picture`, `CT AREA TO FIELD`) |
| -3 | the highlighted characters of the text being edited (`CT SET TEXT ATTRIBUTES`, `CT GET TEXT ATTRIBUTES`) |

A GET command over a scope with several objects returns -1 in a value that differs between them.
Selection belongs to the document, so code can select objects in an offscreen area too, then
act on scope 0.

<!-- BEGIN sample manual_scopes -->
<a id="sample-scopes"></a>

```4d
var $area; $a; $b; $type : Integer
var $left; $top; $right; $bottom : Real
$area:=CT New offscreen area
$a:=CT Draw rectangle($area; 10; 10; 60; 60; 0)
$b:=CT Draw oval($area; 100; 10; 150; 60)
$type:=CT Get object type($area; $b)  // the object's type code
CT SELECT($area; -1; 1)  // scope -1: every object; action 1: select
CT MOVE($area; 0; 20; 80)  // scope 0: the selected objects, moved as a group
CT GET BOUNDARY($area; 0; $left; $top; $right; $bottom)  // the selection's bounds: 20, 80, 160, 130
CT SELECT($area; $a; 0)  // a positive scope is one object ID; action 0: deselect
CT SIZE($area; 0; 80; 80)  // only the oval is still selected
```
<!-- END sample -->

## Colours, patterns, styles and fonts

- **Colour values** are long integers `0x00RRGGBB`. Make them with `CT RGB to color`, whose
  components run from 0 to 65535 (multiply an 8-bit value by 257), or with
  `CT Index to color` from the 256-colour palette of the legacy plugin (1 white, 256 black).
  `CT COLOR TO RGB` and `CT Color to index` go back.
- **Fill patterns:** 1 none, 2 the background (white), 3 solid, 4 to 36 one-colour patterns
  (greys, diagonals, lines, grids and others), and the extension codes 100 to 103, gradients
  (vertical, horizontal, radial, and vertical with the light end at the bottom).
- **Line patterns:** 1 none, 2 white, 3 solid, 4 to 36 dotted and dashed lines.
- **Text styles** add up: 0 plain, 1 bold, 2 italic, 4 underline, 8 outline, 16 shadow.
- **Fonts** are numbers: `CT Font number("Helvetica")` returns one, `CT Font name` the name.
  0 is the platform's interface font. Numbers 1 to 11 are fixed in every session: Helvetica,
  Arial, Times New Roman, Courier New, Verdana, Georgia, Menlo, Segoe UI, Hiragino Sans,
  Yu Gothic UI and Meiryo. Any other font gets the next free number the first time it is named,
  and keeps it until 4D quits. Documents store font numbers, so a document that uses a font
  outside the fixed list can show another font when it is opened in a later session: get the
  number with `CT Font number` in code rather than storing it.
- In SET commands, **-1** usually means "leave this value as it is".

## Errors

Commands do not raise 4D errors. Each one sets an error code, 0 when it succeeded; read it with
`CT Error`, which also returns the message, right after the command. The next `CT` command
replaces it. `CT ON ERROR` installs a method that is also called on every error. On error, numeric
output parameters return -32000. The [error codes](reference/errors.md) are listed in the
reference.

<!-- BEGIN sample manual_errors -->
<a id="sample-errors"></a>

```4d
var $area; $code : Integer
var $message : Text
$area:=CT New offscreen area
CT SET DOCUMENT SIZE($area; 5000; 400)  // larger than 3500 points
$code:=CT Error($message)  // 51 and its message; the next command clears it
If ($code#0)
	// handle the error, or log $message
End if
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

Assign `CT Error` to a variable before testing it: the compiler rejects a bare `CT Error`
assigned directly to an object property.

## Threads and processes

Commands that only work on documents are thread-safe: you can build charts in offscreen areas
and render them with `CT Area to picture` in preemptive processes and workers. The commands that
touch records, fields, files, printing, the clipboard, dialogs or interface events (among them
`CT SAVE DOCUMENT`, `CT OPEN DOCUMENT` and `CT PRINT`) must run in a cooperative process; the
command reference marks each command. An area on a form belongs to its form's process.
