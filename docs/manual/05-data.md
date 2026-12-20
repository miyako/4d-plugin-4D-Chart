# Working with data

![](images/art/data.webp)

A chart's data can come from arrays, from the records of a table, or from ORDA entity
selections. Text objects can show fields and expressions, and a document can be printed once
per record. This chapter covers each way.

## From arrays

`CT Chart arrays(area; type; size; categories; series; values)` is the most direct way, used in
most samples of this manual.

- **categories**: one element per category. A Text, Real, Longint, Integer, Time, Date or
  Boolean array. Numbers and dates are kept as values too, which XY charts use for their X axis.
- **series**: one element per series; its labels are the series names (any of the same types).
- **values**: a Real, Longint, Integer, Time or Date array, holding the first series' value for
  each category, then the second series' values, and so on. It needs at least
  categories × series elements; more are ignored.
- **size**: 1 or 2 the top-left 588 × 400 points of the document (or less, for a smaller document)
  less a 10-point margin; 3 the whole document less a 10-point margin.

Wrong array types give errors 33, 34 and 35; see the [reference](reference/chart.md#ct-chart-arrays).

## From records

Two commands read the **current selection** of a table, field by field, and restore the current
record afterwards. Run them in a cooperative process.

- `CT Chart selection(area; type; size; groupCategory; table; categoryField; valuesFields)`:
  one category per record (or per distinct value of the category field when `groupCategory` is
  1), and **one series per field** of the `valuesFields` array of field numbers.


- `CT Chart data(area; type; size; groupCategory; groupSeries; table; categoryField; seriesField; valuesField)`:
  categories from one field, **one series per distinct value** of another field, and the values
  of a third. Series with equal values are always grouped.

<!-- BEGIN sample manual_chart_selection -->
<a id="sample-chart-selection"></a>

```4d
var $area; $chart : Integer
ARRAY LONGINT($valueFields; 1)
$valueFields{1}:=Field(->[Sales]amount)  // one series per values field
ALL RECORDS([Sales])
ORDER BY([Sales]; [Sales]region; >)
$area:=CT New offscreen area
// one category per distinct region (groupCategory 1), amounts summed
$chart:=CT Chart selection($area; 2; 1; 1; Table(->[Sales]); Field(->[Sales]region); $valueFields)
```
<!-- END sample -->

<!-- BEGIN sample manual_chart_data -->
<a id="sample-chart-data"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $chart : Integer
ALL RECORDS([Sales])
ORDER BY([Sales]; [Sales]quarter; >; [Sales]region; >)
$area:=CT New offscreen area
// categories: quarters; series: one per region; values: the amounts, summed
$chart:=CT Chart data($area; 4; 1; 1; 1; Table(->[Sales]); Field(->[Sales]quarter); Field(->[Sales]region); Field(->[Sales]amount))
CT SAVE DOCUMENT($area; $folder.file("chart-data.png").platformPath; "PNG"; -1)
```
<!-- END sample -->

![A line chart from records: one line per region](images/charts/chart-data.png)


In both, values that fall in the same category and series are added up, and a combination with
no record is a missing value. Date fields give date categories; numeric fields (real, integer,
longint, 64-bit integer, float) give number categories. A table with no selected records gives
error 65.

A chart made this way remembers its table and fields. `CT UPDATE CHART` reads the current
selection again, for example after a query; charts made from arrays are left as they are:

<!-- BEGIN sample manual_update_chart -->
<a id="sample-update-chart"></a>

```4d
QUERY([Sales]; [Sales]quarter="Q1")  // a new current selection
CT UPDATE CHART($area; $chart; 0)  // the chart is rebuilt from it
```
<!-- END sample -->

Chart > New chart... in the editor does the same as these two commands with a panel
([New chart from records](03-editor.md#new-chart-from-records)), and a template's charts made
from records are rebuilt when an area loads it.

## From ORDA

The ChartKit component builds charts straight from entity selections.
`chartFromEntities(type; selection; category; values; series)` makes one category per distinct
value of the `category` attribute, in the order met, and either one series per attribute named
in `values`, or one series per distinct value of `series`. Values are added up per category and
series.

<!-- BEGIN sample manual_orda -->
<a id="sample-orda"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area : cs.Chart.Area
var $sales : cs.SalesSelection
$sales:=ds.Sales.query("amount > :1"; 0).orderBy("quarter")
$area:=cs.Chart.Area.new()
// categories: quarters; one series per region; amounts summed per quarter and region
$area.chartFromEntities("column"; $sales; "quarter"; "amount"; "region") \
.options({stacking: "stacked"}).legend(True; "bottom").title("values"; "Amount")
$area.save($folder.file("orda.png"))
$area.close()
```
<!-- END sample -->

![A stacked column chart from an entity selection](images/charts/orda.png)

Without ChartKit, fill the arrays from ORDA and use `CT Chart arrays`:

<!-- BEGIN sample manual_orda_arrays -->
<a id="sample-orda-arrays"></a>

```4d
var $area; $chart : Integer
var $regions : Collection
var $region : Text
$regions:=ds.Sales.all().distinct("region")
ARRAY TEXT($categories; 0)
ARRAY TEXT($series; 1)
ARRAY REAL($values; 0)
COLLECTION TO ARRAY($regions; $categories)
$series{1}:="Total"
For each ($region; $regions)
	APPEND TO ARRAY($values; ds.Sales.query("region = :1"; $region).sum("amount"))
End for each
$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 6; 1; $categories; $series; $values)
```
<!-- END sample -->

## Field references

A text object can show the value of a field of the current record, or the result of a project
method, kept live:

<!-- BEGIN sample manual_field_reference -->
<a id="sample-field-reference"></a>

```4d
var $area; $text : Integer
ALL RECORDS([Sales])
FIRST RECORD([Sales])
$area:=CT New offscreen area
$text:=CT Draw text($area; 20; 20; 400; 50; "Region: ")
CT INSERT FIELD($area; $text; 8; 8; Table(->[Sales]); Field(->[Sales]region); "")  // at character 8
CT INSERT EXPRESSION($area; $text; 100; 100; "Current date"; "")  // past the end: appended
CT DO COMMAND($area; 6006)  // show the values instead of «[Sales]region» and «Current date»
```
<!-- END sample -->

- `CT INSERT FIELD(area; scope; first; last; table; field; format)` replaces the characters
  between positions `first` and `last` (counted in characters from 0; equal positions insert)
  with a reference to a field. Positions past the end append it.
- `CT INSERT EXPRESSION(area; scope; first; last; expression; format)` does the same with the
  name of a project method, run for its result.
- References read `«[Table]field»` or `«method»`, and show their values after
  `CT DO COMMAND(area; 6006)` (Database > Show Values). Values come from the current record;
  they are refreshed when the mode changes, when a form loads a record, and for each record
  of a print merge.
- The format is a 4D display format for numbers and dates, such as `###,##0.00` or `ISO`.

In the editor, Database > Paste Field..., Format..., Reference and Unreference do the same
([References](03-editor.md#field-and-expression-references)).

## Print merge

`CT PRINT MERGE(area; table; cancellable; printDialog)` prints the area's document once per
record of the table's current selection, each page showing that record's values. The current
record is kept. Printing goes where `CT PRINT` sends it ([Export and printing](06-export-printing.md#printing)):

<!-- BEGIN sample manual_print_merge -->
<a id="sample-print-merge"></a>

```4d
var $folder : 4D.Folder
$folder:=Folder(fk desktop folder)
var $area; $text : Integer
var $destination : Integer
var $previous : Text
$area:=CT New offscreen area
$text:=CT Draw text($area; 40; 40; 400; 70; "Region: ")
CT INSERT FIELD($area; $text; 8; 8; Table(->[Sales]); Field(->[Sales]region); "")
ALL RECORDS([Sales])
GET PRINT OPTION(Destination option; $destination; $previous)
SET PRINT OPTION(Destination option; 3; $folder.file("merge.pdf").platformPath)  // a PDF file (macOS)
CT PRINT MERGE($area; Table(->[Sales]); 0; 0)  // one page per record
SET PRINT OPTION(Destination option; $destination; $previous)
CT DELETE OFFSCREEN AREA($area)
```
<!-- END sample -->

With table 0, an area on a form opens the Print Merge panel instead, where the user
chooses the table; offscreen areas give error 4.

## Documents in records

To keep a chart with a record, store it in a Picture field:

- `CT AREA TO FIELD(area; scope; table; field; saveOption)` puts a PNG of the objects, with the
  document inside, in the field of the current record (save the record yourself). Save option 0
  stores the picture with the document, 1 the picture only (it cannot be edited again), 2 a small
  picture with the document.
- `CT FIELD TO AREA(area; table; field)` loads it back into an area, as an editable document.
- `CT Area to picture` and `CT PICTURE TO AREA` do the same with a picture variable.
