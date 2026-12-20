# Printing

Commands that print a document, or one page per record with field references filled in.

<!-- BEGIN reference -->
| Command | Summary |
|---|---|
| [CT PRINT](#ct-print) | Prints an area's document page. |
| [CT PRINT MERGE](#ct-print-merge) | Prints one page per record of a table's current selection, with field and expression references showing each record's values. |

### CT PRINT

`CT PRINT (area; cancellable; printDialog)`

Prints an area's document page.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `cancellable` | Integer | 1 the user can cancel printing; other values not |
| `printDialog` | Integer | 1 show the print dialog; other values print directly |

- Without Page Setup (CT DO COMMAND 1008) the page is the document; with it, the whole sheet at 100% with the document at the margins.
- Honors 4D's SET PRINT OPTION destination: a PDF file destination (3, macOS) writes the PDF there; a file destination (2) with a path writes the output there without a dialog; otherwise it prints to 4D's current printer.
- Vector PDF on macOS, printer resolution on Windows.

**Difference from the legacy plugin:** Prints the document page (after Page Setup, the whole sheet at 100%, the document at the margins) as vector PDF through the system print system (macOS) or at printer resolution (Windows). When 4D's print destination is a PDF file (SET PRINT OPTION(Destination option; 3; path), macOS) the page is written there. Otherwise it prints to 4D's current printer (SET CURRENT PRINTER), and a file destination (Destination option 2 with a path) writes the output there without a dialog: a PDF on macOS, the printer's output on Windows (a PDF with Microsoft Print to PDF). Without Page Setup the paper takes the document's orientation. Error 20 when cancelled, 59 when no printer is available.

**Errors:** [1](errors.md#error-1) invalid area; [8](errors.md#error-8) page could not be rendered; [20](errors.md#error-20) printing cancelled, or the PDF file destination could not be written; [59](errors.md#error-59) no printer or print system available.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT PRINT(&L;&L;&L)`

**In the manual's samples:** [print](../06-export-printing.md#sample-print)

### CT PRINT MERGE

`CT PRINT MERGE (area; table; cancellable; printDialog)`

Prints one page per record of a table's current selection, with field and expression references showing each record's values.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `table` | Integer | Table number; 0 opens the Create Merge Selection panel in an area on a form (pick the table, the selection prints after OK) and returns at once |
| `cancellable` | Integer | 1 the user can cancel |
| `printDialog` | Integer | 1 show the print dialog |

- An empty selection prints nothing (no error).
- The current record and the area's document are left unchanged.
- Destination and paper are handled as in CT PRINT.

**Difference from the legacy plugin:** One page per record of the current selection, references showing that record's values, printed or written like CT PRINT. The current record is kept. table 0 opens the Create Merge Selection panel in an area shown on a form (choose the table; its current selection is printed after OK) and returns at once; error 4 for an offscreen area.

**Errors:** [1](errors.md#error-1) invalid area (table 0 reports 4 instead); [4](errors.md#error-4) called outside the main process; table 0 when the area is not shown on a form or the database has no tables; [6](errors.md#error-6) invalid table number; [8](errors.md#error-8) pages could not be rendered; [20](errors.md#error-20) cancelled; [59](errors.md#error-59) no printer available.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT PRINT MERGE(&L;&L;&L;&L)`

**In the manual's samples:** [print merge](../05-data.md#sample-print-merge)
<!-- END reference -->
