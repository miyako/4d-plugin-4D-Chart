# Area

Commands that work on a whole area: offscreen areas, documents, pictures, fields and copying between areas.

<!-- BEGIN reference -->
| Command | Summary |
|---|---|
| [CT AREA TO AREA](#ct-area-to-area) | Copies document settings and/or objects from one area to another. |
| [CT AREA TO FIELD](#ct-area-to-field) | Stores objects of an area as a PNG picture in a Picture field of the current record. |
| [CT FIELD TO AREA](#ct-field-to-area) | Loads an area's document from a Picture field of the current record. |
| [CT Area to picture](#ct-area-to-picture) | Returns objects of an area as a PNG picture with the native document embedded. |
| [CT PICTURE TO AREA](#ct-picture-to-area) | Loads an area's document from a picture, or places the picture in it. |
| [CT NEW DOCUMENT](#ct-new-document) | Empties an area: removes all objects and resets its settings to those of the default area. |
| [CT OPEN DOCUMENT](#ct-open-document) | Loads a document file into an area, replacing or appending to its contents. |
| [CT SAVE DOCUMENT](#ct-save-document) | Writes an area's document, or some of its objects, to a file in native or picture format. |
| [CT New offscreen area](#ct-new-offscreen-area) | Creates an invisible area that CT commands can build, export or print. |
| [CT DELETE OFFSCREEN AREA](#ct-delete-offscreen-area) | Deletes an offscreen area and its document. |
| [CT GET AREA BOUNDARY](#ct-get-area-boundary) | Returns a rectangle describing an area: its visible view or its document. |

### CT AREA TO AREA

`CT AREA TO AREA (source; destination; copyCode)`

Copies document settings and/or objects from one area to another.

| Parameter | Type | Description |
|---|---|---|
| `source` | Longint | Source area reference (read, not changed); -1 for the default area |
| `destination` | Longint (output) | Destination area reference (receives the copy); -1 for the default area |
| `copyCode` | Integer | 1 document settings only (they replace the destination's), 2 objects only (appended), 3 both |

- Copied objects get new IDs in the destination and are not selected.

**Errors:** [1](errors.md#error-1) invalid source or destination area; [9](errors.md#error-9) copyCode outside 1-3; [10](errors.md#error-10) source and destination are the same reference (checked first).

**Thread-safe:** yes. **4D syntax:** `CT AREA TO AREA(&L;&L;&L)`

### CT AREA TO FIELD

`CT AREA TO FIELD (area; scope; table; field; saveOption)`

Stores objects of an area as a PNG picture in a Picture field of the current record.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -2 whole document with its settings, -1 all objects (with built-in default settings), 0 selected objects, >0 an object ID |
| `table` | Integer | Table number |
| `field` | Integer | Picture field number |
| `saveOption` | Integer | 1 picture only (PNG at 2x, no embedded document: cannot be restored); 2 small PNG (0.25x) with the document embedded; any other value (normally 0) PNG at 2x with the document embedded |

- The table, field and field type are checked before the area.
- Only sets the field: save the record yourself.
- Restore with CT FIELD TO AREA or CT PICTURE TO AREA.

**Difference from the legacy plugin:** Stores PNG with the embedded document; saveOption 2 stores the native document only.

**Errors:** [1](errors.md#error-1) invalid area; [6](errors.md#error-6) invalid table; [7](errors.md#error-7) invalid field; [8](errors.md#error-8) picture could not be rendered; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects; [54](errors.md#error-54) field is not a Picture field.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT AREA TO FIELD(&L;&L;&L;&L;&L)`

### CT FIELD TO AREA

`CT FIELD TO AREA (area; table; field)`

Loads an area's document from a Picture field of the current record.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `table` | Integer | Table number |
| `field` | Integer | Picture field number |

- A picture with an embedded document (from CT AREA TO FIELD, CT Area to picture, CT SAVE DOCUMENT PNG/SVG) replaces the objects and settings; any other picture replaces all objects with one picture object at 0,0 (settings kept).
- An empty field is ignored.

**Difference from the legacy plugin:** Reads documents stored by CT AREA TO FIELD or CT Area to picture.

**Errors:** [1](errors.md#error-1) invalid area; [6](errors.md#error-6) invalid table; [7](errors.md#error-7) invalid field; [8](errors.md#error-8) picture without an embedded document could not be decoded; [18](errors.md#error-18) embedded document version no longer supported; [19](errors.md#error-19) embedded document from a later version.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT FIELD TO AREA(&L;&L;&L)`

### CT Area to picture

`CT Area to picture (area; scope) → Picture`

Returns objects of an area as a PNG picture with the native document embedded.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -2 whole document with its settings, -1 all objects (with built-in default settings), 0 selected objects, >0 an object ID |

**Returns** (Picture): PNG picture (rendered at 2x) cropped to the scope's objects; the document is embedded so CT PICTURE TO AREA can restore it

- With scope -2 or -1 an empty document gives a picture of the whole page.

**Difference from the legacy plugin:** Returns PNG. The native document is embedded in a PNG text chunk so CT PICTURE TO AREA can restore it.

**Errors:** [1](errors.md#error-1) invalid area; [8](errors.md#error-8) picture could not be rendered; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects.

**Thread-safe:** yes. **4D syntax:** `CT Area to picture(&L;&L):P`

**In the manual's samples:** [documents](../02-concepts.md#sample-documents), [export](../06-export-printing.md#sample-export), [preemptive job](../06-export-printing.md#sample-preemptive-job)

### CT PICTURE TO AREA

`CT PICTURE TO AREA (area; picture)`

Loads an area's document from a picture, or places the picture in it.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `picture` | Picture | Picture; one carrying an embedded 4D Chart document restores that document |

- A picture without an embedded document replaces all objects with one picture object at 0,0.
- An empty picture is ignored.

**Difference from the legacy plugin:** Restores a document embedded by CT Area to picture; any other picture is placed as a picture object.

**Errors:** [1](errors.md#error-1) invalid area; [8](errors.md#error-8) picture could not be decoded; [18](errors.md#error-18) embedded document version no longer supported; [19](errors.md#error-19) embedded document from a later version.

**Thread-safe:** yes. **4D syntax:** `CT PICTURE TO AREA(&L;&P)`

**In the manual's samples:** [documents](../02-concepts.md#sample-documents)

### CT NEW DOCUMENT

`CT NEW DOCUMENT (area)`

Empties an area: removes all objects and resets its settings to those of the default area.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |

- Clears the undo history; unlike CT DO COMMAND 1001 the settings are reset to the default area's (-1).

**Errors:** [1](errors.md#error-1) invalid area.

**Thread-safe:** yes. **4D syntax:** `CT NEW DOCUMENT(&L)`

**In the manual's samples:** [documents](../02-concepts.md#sample-documents)

### CT OPEN DOCUMENT

`CT OPEN DOCUMENT (area; document; mode)`

Loads a document file into an area, replacing or appending to its contents.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `document` | String | Full path of the file: native document (.4dct/JSON) or PNG/SVG with an embedded document |
| `mode` | Integer | 1 append the file's objects to the current document; any other value replaces the document and its settings |

- No file dialog is shown: pass a path.

**Difference from the legacy plugin:** Reads the native format, or a PNG/SVG with an embedded document. Legacy binary documents are not supported (error 17, wrong file type; see docs/legacy-formats.md).

**Errors:** [1](errors.md#error-1) invalid area; [17](errors.md#error-17) file cannot be read, or is not a 4D Chart document (legacy binary documents included); [18](errors.md#error-18) document version no longer supported; [19](errors.md#error-19) document from a later version; [20](errors.md#error-20) document path is empty.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT OPEN DOCUMENT(&L;&T;&L)`

**In the manual's samples:** [documents](../02-concepts.md#sample-documents)

### CT SAVE DOCUMENT

`CT SAVE DOCUMENT (area; document; type; scope)`

Writes an area's document, or some of its objects, to a file in native or picture format.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `document` | Text | Full path of the file to write (overwritten) |
| `type` | String | "", "4DCT" or "JSON": native versioned JSON document; "PNG" (document embedded), "JPEG"/"JPG", "PDF", "SVG" (document embedded); case-insensitive |
| `scope` | Longint | -2 whole document with its settings, -1 all objects (with built-in default settings), 0 selected objects, >0 an object ID |

- With type "" scope 0 saves the whole document (like -2).
- PNG and SVG files can be reopened with CT OPEN DOCUMENT.

**Difference from the legacy plugin:** Writes the versioned native format (JSON). Types: "" or "4DCT" native, "PNG", "JPEG", "PDF", "SVG" export.

**Errors:** [1](errors.md#error-1) invalid area; [8](errors.md#error-8) export failed; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects; [17](errors.md#error-17) unknown type or file cannot be written; [20](errors.md#error-20) document path is empty.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT SAVE DOCUMENT(&L;&T;&T;&L)`

**In the manual's samples:** [first chart](../01-getting-started.md#sample-first-chart), [documents](../02-concepts.md#sample-documents), [objects](../02-concepts.md#sample-objects), [3d](../04-chart-types.md#sample-3d), [axes](../04-chart-types.md#sample-axes), [column options](../04-chart-types.md#sample-column-options), [gallery](../04-chart-types.md#sample-gallery), [pie](../04-chart-types.md#sample-pie), [xy](../04-chart-types.md#sample-xy), [chart data](../05-data.md#sample-chart-data), [export](../06-export-printing.md#sample-export)

### CT New offscreen area

`CT New offscreen area () → Longint`

Creates an invisible area that CT commands can build, export or print.

**Returns** (Longint): Reference of the new offscreen area

- The new area starts with the default area's (-1) settings.
- Free it with CT DELETE OFFSCREEN AREA. Dialog panels, Go to Full Window and Save as Template are not available for offscreen areas (error 4).

**Thread-safe:** yes. **4D syntax:** `CT New offscreen area():L`

**In the manual's samples:** [first chart](../01-getting-started.md#sample-first-chart), [documents](../02-concepts.md#sample-documents), [errors](../02-concepts.md#sample-errors), [objects](../02-concepts.md#sample-objects), [scopes](../02-concepts.md#sample-scopes), [text styles](../03-editor.md#sample-text-styles), [3d](../04-chart-types.md#sample-3d), [axes](../04-chart-types.md#sample-axes), [chart part](../04-chart-types.md#sample-chart-part), [column options](../04-chart-types.md#sample-column-options), [gallery](../04-chart-types.md#sample-gallery), [pie](../04-chart-types.md#sample-pie), [xy](../04-chart-types.md#sample-xy), [chart data](../05-data.md#sample-chart-data), [chart selection](../05-data.md#sample-chart-selection), [field reference](../05-data.md#sample-field-reference), [orda arrays](../05-data.md#sample-orda-arrays), [print merge](../05-data.md#sample-print-merge), [export](../06-export-printing.md#sample-export), [preemptive job](../06-export-printing.md#sample-preemptive-job), [print](../06-export-printing.md#sample-print)

### CT DELETE OFFSCREEN AREA

`CT DELETE OFFSCREEN AREA (area)`

Deletes an offscreen area and its document.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | Offscreen area reference returned by CT New offscreen area |

**Errors:** [1](errors.md#error-1) not an existing offscreen area (form areas cannot be deleted).

**Thread-safe:** yes. **4D syntax:** `CT DELETE OFFSCREEN AREA(&L)`

**In the manual's samples:** [first chart](../01-getting-started.md#sample-first-chart), [documents](../02-concepts.md#sample-documents), [errors](../02-concepts.md#sample-errors), [objects](../02-concepts.md#sample-objects), [3d](../04-chart-types.md#sample-3d), [axes](../04-chart-types.md#sample-axes), [column options](../04-chart-types.md#sample-column-options), [gallery](../04-chart-types.md#sample-gallery), [pie](../04-chart-types.md#sample-pie), [xy](../04-chart-types.md#sample-xy), [print merge](../05-data.md#sample-print-merge), [export](../06-export-printing.md#sample-export), [preemptive job](../06-export-printing.md#sample-preemptive-job), [print](../06-export-printing.md#sample-print)

### CT GET AREA BOUNDARY

`CT GET AREA BOUNDARY (area; boundaryCode; left; top; right; bottom)`

Returns a rectangle describing an area: its visible view or its document.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `boundaryCode` | Integer | 1 visible size of an area on a form (0, 0, view width, view height); any other value, or an offscreen area: the document (0, 0, width, height) |
| `left` | Real (output) | Output: left (points) |
| `top` | Real (output) | Output: top |
| `right` | Real (output) | Output: right |
| `bottom` | Real (output) | Output: bottom |

- Area -1 is not accepted.

**Errors:** [1](errors.md#error-1) invalid area (outputs -32000).

**Thread-safe:** yes. **4D syntax:** `CT GET AREA BOUNDARY(&L;&L;&8;&8;&8;&8)`
<!-- END reference -->
