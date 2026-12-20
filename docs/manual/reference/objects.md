# Objects

Commands that draw objects (text, lines, rectangles, ovals, polygons, pictures), find them, select, move, size and align them, and read or set their text, line and fill attributes.

<!-- BEGIN reference -->
| Command | Summary |
|---|---|
| [CT Draw text](#ct-draw-text) | Creates a text object in the given rectangle. |
| [CT Draw line](#ct-draw-line) | Creates a line from (left; top) to (right; bottom). |
| [CT Draw rectangle](#ct-draw-rectangle) | Creates a rectangle, optionally with rounded corners. |
| [CT Draw oval](#ct-draw-oval) | Creates an oval inscribed in the given rectangle. |
| [CT Array to polygon](#ct-array-to-polygon) | Creates a polygon from arrays of vertex coordinates. |
| [CT Place picture](#ct-place-picture) | Places a picture as a picture object with its top-left corner at (left; top). |
| [CT Get ID](#ct-get-id) | Returns the ID of the object at a given position in a list of objects. |
| [CT Get object type](#ct-get-object-type) | Returns the type code of the objects in a scope. |
| [CT Get refnum](#ct-get-refnum) | Returns the user reference number of the objects in a scope. |
| [CT SET REFNUM](#ct-set-refnum) | Sets the user reference number of the objects in a scope, or the default for new objects. |
| [CT GET BOUNDARY](#ct-get-boundary) | Returns the bounding rectangle of the objects in a scope. |
| [CT GET TEXT ATTRIBUTES](#ct-get-text-attributes) | Returns the text attributes of a scope. |
| [CT SET TEXT ATTRIBUTES](#ct-set-text-attributes) | Sets the text attributes of a scope; pass -1 for any attribute to leave it unchanged. |
| [CT GET LINE ATTRIBUTES](#ct-get-line-attributes) | Returns the line (frame) attributes of a scope. |
| [CT SET LINE ATTRIBUTES](#ct-set-line-attributes) | Sets the line (frame) attributes of a scope; -1 leaves an attribute unchanged. |
| [CT GET FILL ATTRIBUTES](#ct-get-fill-attributes) | Returns the fill attributes of a scope. |
| [CT SET FILL ATTRIBUTES](#ct-set-fill-attributes) | Sets the fill attributes of a scope; -1 leaves an attribute unchanged. |
| [CT SELECT](#ct-select) | Selects, deselects or toggles the selection of objects. |
| [CT MOVE](#ct-move) | Moves the objects of a scope together so that their bounding rectangle's top-left corner is at (newLeft; newTop). |
| [CT SIZE](#ct-size) | Resizes each object of a scope to the given width and height, keeping its top-left corner. |
| [CT Count](#ct-count) | Returns the number of objects in a scope. |
| [CT ALIGN](#ct-align) | Aligns the objects of a scope on their common bounding rectangle. |
| [CT GET HIGHLIGHT](#ct-get-highlight) | Returns the highlighted character range of the text object being edited. |
| [CT SET HIGHLIGHT](#ct-set-highlight) | Starts editing a text object and highlights a range of its characters. |
| [CT INSERT FIELD](#ct-insert-field) | Inserts a live reference to a 4D field into a text object, replacing a character range. |
| [CT INSERT EXPRESSION](#ct-insert-expression) | Inserts a live reference to a project method into a text object, replacing a character range. |
| [CT SET LINES ATTRIBUTES](#ct-set-lines-attributes) | Sets line attributes of several objects at once from parallel arrays. |
| [CT SET FILLS ATTRIBUTES](#ct-set-fills-attributes) | Sets fill attributes of several objects at once from parallel arrays. |

### CT Draw text

`CT Draw text (area; left; top; right; bottom; text) → Longint`

Creates a text object in the given rectangle.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `left` | Real | Left coordinate in points (document coordinates) |
| `top` | Real | Top coordinate in points (document coordinates) |
| `right` | Real | Right coordinate in points (document coordinates) |
| `bottom` | Real | Bottom coordinate in points (document coordinates) |
| `text` | Text | Text to show (Unicode) |

**Returns** (Longint): New object ID, or -32000 on error

- Uses the default text style (scope -2 of CT SET TEXT ATTRIBUTES), with no fill and no frame.
- The rectangle is normalized if reversed.

**Errors:** [1](errors.md#error-1) invalid area; [26](errors.md#error-26) document already holds 32000 objects; [50](errors.md#error-50) a coordinate is not a finite number.

**Thread-safe:** yes. **4D syntax:** `CT Draw text(&L;&8;&8;&8;&8;&T):L`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects), [text styles](../03-editor.md#sample-text-styles), [field reference](../05-data.md#sample-field-reference), [print merge](../05-data.md#sample-print-merge), [export](../06-export-printing.md#sample-export)

### CT Draw line

`CT Draw line (area; left; top; right; bottom; arrowhead) → Longint`

Creates a line from (left; top) to (right; bottom).

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `left` | Real | Start horizontal coordinate (points) |
| `top` | Real | Start vertical coordinate |
| `right` | Real | End horizontal coordinate |
| `bottom` | Real | End vertical coordinate |
| `arrowhead` | Integer | 0 none, 1 at start, 2 at end, 3 both; values above 3 are clamped; negative uses the document's default arrow |

**Returns** (Longint): New object ID, or -32000 on error

- Uses the default line attributes (scope -2).

**Errors:** [1](errors.md#error-1) invalid area; [26](errors.md#error-26) document already holds 32000 objects; [50](errors.md#error-50) a coordinate is not a finite number.

**Thread-safe:** yes. **4D syntax:** `CT Draw line(&L;&8;&8;&8;&8;&L):L`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects)

### CT Draw rectangle

`CT Draw rectangle (area; left; top; right; bottom; round) → Longint`

Creates a rectangle, optionally with rounded corners.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `left` | Real | Left coordinate in points (document coordinates) |
| `top` | Real | Top coordinate in points (document coordinates) |
| `right` | Real | Right coordinate in points (document coordinates) |
| `bottom` | Real | Bottom coordinate in points (document coordinates) |
| `round` | Real | Corner rounding in points; 0 square corners |

**Returns** (Longint): New object ID, or -32000 on error

- Uses the default line and fill attributes (scope -2). Object type 6 whether rounded or not.

**Errors:** [1](errors.md#error-1) invalid area; [26](errors.md#error-26) document already holds 32000 objects; [40](errors.md#error-40) round is negative; [50](errors.md#error-50) a coordinate is not a finite number.

**Thread-safe:** yes. **4D syntax:** `CT Draw rectangle(&L;&8;&8;&8;&8;&8):L`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects), [scopes](../02-concepts.md#sample-scopes)

### CT Draw oval

`CT Draw oval (area; left; top; right; bottom) → Longint`

Creates an oval inscribed in the given rectangle.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `left` | Real | Left coordinate in points (document coordinates) |
| `top` | Real | Top coordinate in points (document coordinates) |
| `right` | Real | Right coordinate in points (document coordinates) |
| `bottom` | Real | Bottom coordinate in points (document coordinates) |

**Returns** (Longint): New object ID, or -32000 on error

- Uses the default line and fill attributes (scope -2).

**Errors:** [1](errors.md#error-1) invalid area; [26](errors.md#error-26) document already holds 32000 objects; [50](errors.md#error-50) a coordinate is not a finite number.

**Thread-safe:** yes. **4D syntax:** `CT Draw oval(&L;&8;&8;&8;&8):L`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects), [scopes](../02-concepts.md#sample-scopes)

### CT Array to polygon

`CT Array to polygon (area; arrayH; arrayV) → Longint`

Creates a polygon from arrays of vertex coordinates.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `arrayH` | Real array | Numeric array of horizontal vertex coordinates (points) |
| `arrayV` | Real array | Numeric array of vertical vertex coordinates, same size as arrayH |

**Returns** (Longint): New object ID, or -32000 on error

- Uses the default line and fill attributes (scope -2).

**Errors:** [1](errors.md#error-1) invalid area; [26](errors.md#error-26) document already holds 32000 objects; [35](errors.md#error-35) arrays are not numeric arrays; [49](errors.md#error-49) arrays of different sizes or fewer than 2 vertices; [50](errors.md#error-50) a coordinate is not a finite number.

**Thread-safe:** yes. **4D syntax:** `CT Array to polygon(&L;&Y;&Y):L`

### CT Place picture

`CT Place picture (area; picture; left; top) → Longint`

Places a picture as a picture object with its top-left corner at (left; top).

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `picture` | Picture | Picture (any format 4D can provide; non-PNG/JPEG data is converted) |
| `left` | Real | Left coordinate in points |
| `top` | Real | Top coordinate in points |

**Returns** (Longint): New object ID, or -32000 on error

- The object takes the picture's pixel dimensions as its size in points.

**Errors:** [1](errors.md#error-1) invalid area; [8](errors.md#error-8) picture empty or cannot be decoded; [26](errors.md#error-26) document already holds 32000 objects.

**Thread-safe:** yes. **4D syntax:** `CT Place picture(&L;&P;&8;&8):L`

### CT Get ID

`CT Get ID (area; scope; index) → Longint`

Returns the ID of the object at a given position in a list of objects.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -1 all objects of the document, 0 selected objects, >0 ID of a group (its members) |
| `index` | Longint | 1-based position, in back-to-front (stacking) order |

**Returns** (Longint): Object ID, or -32000 on error

- Groups count as one object in scopes -1 and 0.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) group ID not found; [13](errors.md#error-13) scope ID is not a group; [14](errors.md#error-14) index out of range.

**Thread-safe:** yes. **4D syntax:** `CT Get ID(&L;&L;&L):L`

### CT Get object type

`CT Get object type (area; scope) → Integer`

Returns the type code of the objects in a scope.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -1 all objects, 0 selected objects, >0 an object ID |

**Returns** (Integer): Object type: 1 text, 3 picture, 5 chart, 6 rectangle (incl. rounded), 7 polygon, 8 oval, 10 line, 11 group; -1 if the scope holds different types; -32000 on error

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) scope 0 and nothing selected; [16](errors.md#error-16) scope -1 and no objects.

**Thread-safe:** yes. **4D syntax:** `CT Get object type(&L;&L):L`

**In the manual's samples:** [scopes](../02-concepts.md#sample-scopes)

### CT Get refnum

`CT Get refnum (area; scope) → Longint`

Returns the user reference number of the objects in a scope.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -2 document defaults (used by new objects), -1 all objects, 0 selected objects, >0 an object ID |

**Returns** (Longint): Reference number; -1 if objects in the scope differ; -32000 on error

- Reference numbers are free values for your own use; new objects get the default (scope -2), initially 0.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects.

**Thread-safe:** yes. **4D syntax:** `CT Get refnum(&L;&L):L`

### CT SET REFNUM

`CT SET REFNUM (area; scope; refNum)`

Sets the user reference number of the objects in a scope, or the default for new objects.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -2 document defaults (used by new objects), -1 all objects, 0 selected objects, >0 an object ID |
| `refNum` | Longint | Reference number to store |

**Difference from the legacy plugin:** An object ID that does not exist reports error 12 (invalid object ID); the reference says the command then does nothing.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects.

**Thread-safe:** yes. **4D syntax:** `CT SET REFNUM(&L;&L;&L)`

### CT GET BOUNDARY

`CT GET BOUNDARY (area; scope; left; top; right; bottom)`

Returns the bounding rectangle of the objects in a scope.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -1 all objects, 0 selected objects, >0 an object ID |
| `left` | Real (output) | Output: left (points) |
| `top` | Real (output) | Output: top |
| `right` | Real (output) | Output: right |
| `bottom` | Real (output) | Output: bottom |

- Outputs are -32000 on error.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects.

**Thread-safe:** yes. **4D syntax:** `CT GET BOUNDARY(&L;&L;&8;&8;&8;&8)`

**In the manual's samples:** [scopes](../02-concepts.md#sample-scopes)

### CT GET TEXT ATTRIBUTES

`CT GET TEXT ATTRIBUTES (area; scope; fontID; fontSize; style; color; justification)`

Returns the text attributes of a scope.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `scope` | Longint | -3 highlighted characters of the text being edited, -2 document defaults (used by new objects), -1 all objects, 0 selected objects, >0 an object ID |
| `fontID` | Integer (output) | Output: font number (see CT Font number) |
| `fontSize` | Integer (output) | Output: size in points |
| `style` | Integer (output) | Output: style bits (0 plain, 1 bold, 2 italic, 4 underline, 8 outline, 16 shadow; summed) |
| `color` | Longint (output) | Output: colour longint 0x00RRGGBB |
| `justification` | Integer (output) | Output: 0 left, 1 center, 2 right |

- A value that differs across the objects in scope is returned as -1.
- Scope -3 returns the first highlighted character's attributes (at a caret: the style text typed there takes) and the object's justification.
- Outputs are -32000 on error.

**Difference from the legacy plugin:** Scope -3 returns the first highlighted character's attributes (at a caret: the style text typed there takes) and the object's justification; error 46 when no text is edited. Other scopes return the object's own style.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects; [46](errors.md#error-46) scope -3 while no text is being edited.

**Thread-safe:** yes. **4D syntax:** `CT GET TEXT ATTRIBUTES(&L;&L;&L;&L;&L;&L;&L)`

**In the manual's samples:** [text styles](../03-editor.md#sample-text-styles)

### CT SET TEXT ATTRIBUTES

`CT SET TEXT ATTRIBUTES (area; scope; fontID; fontSize; style; color; justification)`

Sets the text attributes of a scope; pass -1 for any attribute to leave it unchanged.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `scope` | Longint | -3 highlighted characters of the text being edited, -2 document defaults (used by new objects), -1 all objects, 0 selected objects, >0 an object ID |
| `fontID` | Integer | Font number (CT Font number); -1 no change |
| `fontSize` | Integer | Size in points, 1-1000; -1 no change |
| `style` | Integer | Style bits: 0 plain, 1 bold, 2 italic, 4 underline, 8 outline, 16 shadow (sum); -1 no change |
| `color` | Longint | Colour longint 0x00RRGGBB (CT RGB to color, CT Index to color); -1 no change |
| `justification` | Integer | 0 left, 1 center, 2 right; -1 no change |

- On objects it applies to all their characters, to group members, and for charts to axis labels, titles and legend text.
- Scope -3 styles only the highlighted characters (nothing if the highlight is empty); justification still applies to the whole object.

**Difference from the legacy plugin:** Scope -3 applies font, size, style and colour to the highlighted characters of the text being edited (nothing when the highlight is empty; justification is the whole object's; error 46 when no text is edited). Other scopes set the whole object, its styled characters included.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects; [46](errors.md#error-46) scope -3 while no text is being edited; [64](errors.md#error-64) size outside 1-1000.

**Thread-safe:** yes. **4D syntax:** `CT SET TEXT ATTRIBUTES(&L;&L;&L;&L;&L;&L;&L)`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects), [text styles](../03-editor.md#sample-text-styles)

### CT GET LINE ATTRIBUTES

`CT GET LINE ATTRIBUTES (area; scope; pattern; color; lineWidth)`

Returns the line (frame) attributes of a scope.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `scope` | Longint | -2 document defaults (used by new objects), -1 all objects, 0 selected objects, >0 an object ID |
| `pattern` | Integer (output) | Output: Line pattern: 1 none, 2 background (white), 3 solid, 4-36 bitmap patterns |
| `color` | Longint (output) | Output: colour longint 0x00RRGGBB |
| `lineWidth` | Real (output) | Output: line width in points |

- A value that differs across the scope is returned as -1; outputs are -32000 on error.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects.

**Thread-safe:** yes. **4D syntax:** `CT GET LINE ATTRIBUTES(&L;&L;&L;&L;&8)`

### CT SET LINE ATTRIBUTES

`CT SET LINE ATTRIBUTES (area; scope; pattern; color; lineWidth)`

Sets the line (frame) attributes of a scope; -1 leaves an attribute unchanged.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `scope` | Longint | -2 document defaults (used by new objects), -1 all objects, 0 selected objects, >0 an object ID |
| `pattern` | Integer | Line pattern: 1 none, 2 background (white), 3 solid, 4-36 bitmap patterns; -1 no change |
| `color` | Longint | Colour longint 0x00RRGGBB; -1 no change |
| `lineWidth` | Real | Width in points; -1 no change |

- Applies to group members too.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) pattern outside 1-36, or invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects.

**Thread-safe:** yes. **4D syntax:** `CT SET LINE ATTRIBUTES(&L;&L;&L;&L;&8)`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects)

### CT GET FILL ATTRIBUTES

`CT GET FILL ATTRIBUTES (area; scope; pattern; color)`

Returns the fill attributes of a scope.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `scope` | Longint | -2 document defaults (used by new objects), -1 all objects, 0 selected objects, >0 an object ID |
| `pattern` | Integer (output) | Output: Fill pattern: 1 none, 2 background (white), 3 solid, 4-36 bitmap patterns; extension 100 vertical gradient (lighter top), 101 horizontal (lighter left), 102 radial (lighter centre), 103 vertical (darker top) |
| `color` | Longint (output) | Output: colour longint 0x00RRGGBB |

- A value that differs across the scope is returned as -1; outputs are -32000 on error.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects.

**Thread-safe:** yes. **4D syntax:** `CT GET FILL ATTRIBUTES(&L;&L;&L;&L)`

### CT SET FILL ATTRIBUTES

`CT SET FILL ATTRIBUTES (area; scope; pattern; color)`

Sets the fill attributes of a scope; -1 leaves an attribute unchanged.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `scope` | Longint | -2 document defaults (used by new objects), -1 all objects, 0 selected objects, >0 an object ID |
| `pattern` | Integer | Fill pattern: 1 none, 2 background (white), 3 solid, 4-36 bitmap patterns; extension 100 vertical gradient (lighter top), 101 horizontal (lighter left), 102 radial (lighter centre), 103 vertical (darker top); -1 no change |
| `color` | Longint | Colour longint 0x00RRGGBB; -1 no change |

- Lines are skipped; applies to group members too.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid pattern or scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects.

**Thread-safe:** yes. **4D syntax:** `CT SET FILL ATTRIBUTES(&L;&L;&L;&L)`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects)

### CT SELECT

`CT SELECT (area; scope; action)`

Selects, deselects or toggles the selection of objects.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -1 all objects, 0 selected objects, >0 an object ID |
| `action` | Integer | 0 deselect, 1 select, 2 toggle |

- Scope 0 acts on the currently selected objects (e.g. action 0 deselects them).

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) action outside 0-2 or scope below -1; [12](errors.md#error-12) object ID not found.

**Thread-safe:** yes. **4D syntax:** `CT SELECT(&L;&L;&L)`

**In the manual's samples:** [scopes](../02-concepts.md#sample-scopes), [gallery](../04-chart-types.md#sample-gallery), [export](../06-export-printing.md#sample-export)

### CT MOVE

`CT MOVE (area; scope; newLeft; newTop)`

Moves the objects of a scope together so that their bounding rectangle's top-left corner is at (newLeft; newTop).

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -1 all objects, 0 selected objects, >0 an object ID |
| `newLeft` | Real | New left in points |
| `newTop` | Real | New top in points |

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects; [23](errors.md#error-23) the objects would end beyond the ±3500-point limits.

**Thread-safe:** yes. **4D syntax:** `CT MOVE(&L;&L;&8;&8)`

**In the manual's samples:** [scopes](../02-concepts.md#sample-scopes)

### CT SIZE

`CT SIZE (area; scope; width; height)`

Resizes each object of a scope to the given width and height, keeping its top-left corner.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -1 all objects, 0 selected objects, >0 an object ID |
| `width` | Real | New width in points; -1 keeps the current width |
| `height` | Real | New height in points; -1 keeps the current height |

- Polygon/line points and group members are scaled proportionally.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) object ID not found; [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects; [51](errors.md#error-51) negative size other than -1.

**Thread-safe:** yes. **4D syntax:** `CT SIZE(&L;&L;&8;&8)`

**In the manual's samples:** [scopes](../02-concepts.md#sample-scopes)

### CT Count

`CT Count (area; scope) → Integer`

Returns the number of objects in a scope.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -1 all objects of the document, 0 selected objects, >0 ID of a group (number of members) |

**Returns** (Integer): Number of objects, or -32000 on error

- A group counts as one object in scopes -1 and 0; an empty document returns 0 without error.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid scope; [12](errors.md#error-12) group ID not found; [13](errors.md#error-13) scope ID is not a group.

**Thread-safe:** yes. **4D syntax:** `CT Count(&L;&L):L`

### CT ALIGN

`CT ALIGN (area; scope; horizontal; vertical)`

Aligns the objects of a scope on their common bounding rectangle.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | -1 all objects or 0 selected objects |
| `horizontal` | Integer | 0 no change, 1 left edges, 2 centres, 3 right edges |
| `vertical` | Integer | 0 no change, 1 top edges, 2 centres, 3 bottom edges |

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) scope is an object ID (or otherwise invalid); [15](errors.md#error-15) no selection; [16](errors.md#error-16) no objects.

**Thread-safe:** yes. **4D syntax:** `CT ALIGN(&L;&L;&L;&L)`

### CT GET HIGHLIGHT

`CT GET HIGHLIGHT (area; first; last)`

Returns the highlighted character range of the text object being edited.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `first` | Integer (output) | Output: offset of the first highlighted character (0 = before the first character) |
| `last` | Integer (output) | Output: offset just after the last highlighted character (first = last is a caret) |

**Errors:** [1](errors.md#error-1) invalid area; [46](errors.md#error-46) no text is being edited (outputs -32000).

**Thread-safe:** yes. **4D syntax:** `CT GET HIGHLIGHT(&L;&L;&L)`

### CT SET HIGHLIGHT

`CT SET HIGHLIGHT (area; scope; first; last)`

Starts editing a text object and highlights a range of its characters.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | >0 a text object ID, 0 the first selected object, -1 the first object of the document |
| `first` | Integer | Offset where the highlight starts (0 = before the first character) |
| `last` | Integer | Offset where it ends; equal to first for a caret |

- If the target is not a text object (or none exists) nothing happens and no error is set.
- Offsets are clamped to the text length; the object becomes the only selected object.

**Errors:** [1](errors.md#error-1) invalid area.

**Thread-safe:** yes. **4D syntax:** `CT SET HIGHLIGHT(&L;&L;&L;&L)`

### CT INSERT FIELD

`CT INSERT FIELD (area; scope; first; last; table; field; format)`

Inserts a live reference to a 4D field into a text object, replacing a character range.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | >0 a text object ID, 0 the first selected object, -1 the first object of the document |
| `first` | Integer | Offset where the replaced range starts (0 = start of text) |
| `last` | Integer | Offset where it ends (= first to insert without replacing) |
| `table` | Integer | Table number |
| `field` | Integer | Field number |
| `format` | String | Optional display format for numbers/dates (empty for default) |

- The reference shows as «[Table]Field», or the field's value of the current record in Show Values mode (CT DO COMMAND 6006).
- Values refresh when the mode switches, when a form loads a record, and per record in CT PRINT MERGE.
- Does nothing if the target is not a text object.
- The table and field are checked before the area. The insertion is undoable.

**Difference from the legacy plugin:** Inserts a live reference shown as «[Table]Field» or, in Show Values mode (6006), as its value. Values are refreshed when the mode is switched, when a form loads a record and per record in CT PRINT MERGE.

**Errors:** [1](errors.md#error-1) invalid area; [3](errors.md#error-3) too many references in the object; [6](errors.md#error-6) invalid table number; [7](errors.md#error-7) invalid field number.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT INSERT FIELD(&L;&L;&L;&L;&L;&L;&T)`

**In the manual's samples:** [field reference](../05-data.md#sample-field-reference), [print merge](../05-data.md#sample-print-merge)

### CT INSERT EXPRESSION

`CT INSERT EXPRESSION (area; scope; first; last; expression; format)`

Inserts a live reference to a project method into a text object, replacing a character range.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `scope` | Longint | >0 a text object ID, 0 the first selected object, -1 the first object of the document |
| `first` | Integer | Offset where the replaced range starts |
| `last` | Integer | Offset where it ends (= first to insert) |
| `expression` | String | Project method name; it is called without parameters and its result is shown |
| `format` | String | Optional display format applied to a numeric or date result |

- Shown as «method» or, in Show Values mode, the method's formatted result; if the method does not exist its name is shown.
- Does nothing if the target is not a text object.

**Difference from the legacy plugin:** Inserts a live reference to a project method, shown as «method» or its formatted result (see CT INSERT FIELD).

**Errors:** [1](errors.md#error-1) invalid area; [3](errors.md#error-3) too many references in the object.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT INSERT EXPRESSION(&L;&L;&L;&L;&T;&T)`

**In the manual's samples:** [field reference](../05-data.md#sample-field-reference)

### CT SET LINES ATTRIBUTES

`CT SET LINES ATTRIBUTES (area; objects; patterns; colors; lineWidths)`

Sets line attributes of several objects at once from parallel arrays.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `objects` | Longint array | Longint array of object IDs |
| `patterns` | Integer array | Line patterns (1-36), -1 no change |
| `colors` | Longint array | Colour longints 0x00RRGGBB, -1 no change |
| `lineWidths` | Real array | Widths in points, -1 no change |

- Missing elements in a shorter array count as -1 (no change).
- Stops at the first failing element; earlier ones stay applied.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid pattern; [12](errors.md#error-12) object ID not found; [35](errors.md#error-35) a parameter is not an array.

**Thread-safe:** yes. **4D syntax:** `CT SET LINES ATTRIBUTES(&L;&Y;&Y;&Y;&Y)`

### CT SET FILLS ATTRIBUTES

`CT SET FILLS ATTRIBUTES (area; objects; patterns; colors)`

Sets fill attributes of several objects at once from parallel arrays.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `objects` | Longint array | Longint array of object IDs |
| `patterns` | Integer array | Fill patterns (1-36, 100-103), -1 no change |
| `colors` | Longint array | Colour longints 0x00RRGGBB, -1 no change |

- Missing elements in a shorter array count as -1 (no change).
- Stops at the first failing element.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid pattern; [12](errors.md#error-12) object ID not found; [35](errors.md#error-35) a parameter is not an array.

**Thread-safe:** yes. **4D syntax:** `CT SET FILLS ATTRIBUTES(&L;&Y;&Y;&Y)`
<!-- END reference -->
