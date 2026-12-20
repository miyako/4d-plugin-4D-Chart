# Utilities

Colours, palette indexes, fonts and the clipboard.

<!-- BEGIN reference -->
| Command | Summary |
|---|---|
| [CT RGB to color](#ct-rgb-to-color) | Converts 16-bit red, green and blue components to a colour longint. |
| [CT COLOR TO RGB](#ct-color-to-rgb) | Splits a colour longint into 16-bit red, green and blue components. |
| [CT Index to color](#ct-index-to-color) | Returns the colour longint of an entry in the 256-colour palette. |
| [CT Color to index](#ct-color-to-index) | Returns the palette index nearest to a colour. |
| [CT Font name](#ct-font-name) | Returns the font name for a 4D Chart font number. |
| [CT Font number](#ct-font-number) | Returns the 4D Chart font number for a font name, registering the name if it is new. |
| [CT Clipboard to picture](#ct-clipboard-to-picture) | Returns the picture on the system clipboard. |
| [CT PICTURE TO CLIPBOARD](#ct-picture-to-clipboard) | Puts a picture on the system clipboard as PNG. |

### CT RGB to color

`CT RGB to color (red; green; blue) → Longint`

Converts 16-bit red, green and blue components to a colour longint.

| Parameter | Type | Description |
|---|---|---|
| `red` | Longint | Red, 0-65535 |
| `green` | Longint | Green, 0-65535 |
| `blue` | Longint | Blue, 0-65535 |

**Returns** (Longint): Colour longint 0x00RRGGBB (each component reduced to 8 bits by dropping the low byte), or -32000 on error

**Difference from the legacy plugin:** Color longint is 0x00RRGGBB; 16-bit components are reduced to 8 bits.

**Errors:** [41](errors.md#error-41) a component outside 0-65535.

**Thread-safe:** yes. **4D syntax:** `CT RGB to color(&L;&L;&L):L`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects), [axes](../04-chart-types.md#sample-axes)

### CT COLOR TO RGB

`CT COLOR TO RGB (color; red; green; blue)`

Splits a colour longint into 16-bit red, green and blue components.

| Parameter | Type | Description |
|---|---|---|
| `color` | Longint | Colour longint 0x00RRGGBB (0-0xFFFFFF) |
| `red` | Longint (output) | Output: red 0-65535 |
| `green` | Longint (output) | Output: green 0-65535 |
| `blue` | Longint (output) | Output: blue 0-65535 |

- Each 8-bit channel is scaled by 257 (0xFF gives 65535).

**Difference from the legacy plugin:** Returns 8-bit components scaled to 0..65535 (value * 257).

**Errors:** [42](errors.md#error-42) colour outside 0-0xFFFFFF (outputs -32000).

**Thread-safe:** yes. **4D syntax:** `CT COLOR TO RGB(&L;&L;&L;&L)`

### CT Index to color

`CT Index to color (index) → Longint`

Returns the colour longint of an entry in the 256-colour palette.

| Parameter | Type | Description |
|---|---|---|
| `index` | Integer | Palette index 1-256: 1-215 a 6x6x6 colour cube from white (1) downward, 216-225 reds, 226-235 greens, 236-245 blues, 246-255 greys (light to dark), 256 black |

**Returns** (Longint): Colour longint 0x00RRGGBB, or -32000 on error

- The same indices are used by colour commands 10001-10256, 19001-19256, 21001-21256 of CT DO COMMAND.

**Difference from the legacy plugin:** Index palette is the classic Macintosh 256-color system palette (1 = white, 256 = black).

**Errors:** [43](errors.md#error-43) index outside 1-256.

**Thread-safe:** yes. **4D syntax:** `CT Index to color(&L):L`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects), [3d](../04-chart-types.md#sample-3d), [chart part](../04-chart-types.md#sample-chart-part)

### CT Color to index

`CT Color to index (color) → Integer`

Returns the palette index nearest to a colour.

| Parameter | Type | Description |
|---|---|---|
| `color` | Longint | Colour longint 0x00RRGGBB (0-0xFFFFFF) |

**Returns** (Integer): Index 1-256 of the nearest palette colour (smallest RGB distance), or -32000 on error

**Difference from the legacy plugin:** Returns the nearest index in the 256-color palette.

**Errors:** [42](errors.md#error-42) colour outside 0-0xFFFFFF.

**Thread-safe:** yes. **4D syntax:** `CT Color to index(&L):L`

### CT Font name

`CT Font name (fontNumber) → String`

Returns the font name for a 4D Chart font number.

| Parameter | Type | Description |
|---|---|---|
| `fontNumber` | Integer | Font number (from CT Font number or CT GET TEXT ATTRIBUTES) |

**Returns** (String): Font name; empty for 0 (the default/UI font) or an unknown number

- Built-in numbers: 0 default, 1 Helvetica, 2 Arial, 3 Times New Roman, 4 Courier New, 5 Verdana, 6 Georgia, 7 Menlo, 8 Segoe UI, 9 Hiragino Sans, 10 Yu Gothic UI, 11 Meiryo; others are numbered as registered during the session.

**Difference from the legacy plugin:** Font numbers are stable per process; 0 is the platform UI font.

**Errors:** [64](errors.md#error-64) unknown font number (other than 0).

**Thread-safe:** yes. **4D syntax:** `CT Font name(&L):T`

### CT Font number

`CT Font number (fontName) → Integer`

Returns the 4D Chart font number for a font name, registering the name if it is new.

| Parameter | Type | Description |
|---|---|---|
| `fontName` | String | Font family name |

**Returns** (Integer): Font number, or -32000 for an empty name

- An unknown name is given a new number (whether or not the font is installed); numbers beyond the built-in ones last only for the session.

**Difference from the legacy plugin:** Unknown names are registered and given a new number.

**Errors:** [64](errors.md#error-64) empty font name.

**Thread-safe:** yes. **4D syntax:** `CT Font number(&T):L`

**In the manual's samples:** [objects](../02-concepts.md#sample-objects)

### CT Clipboard to picture

`CT Clipboard to picture () → Picture`

Returns the picture on the system clipboard.

**Returns** (Picture): PNG picture (other image data on the clipboard is converted to PNG)

**Difference from the legacy plugin:** Reads PNG, TIFF or PDF from the system clipboard and returns PNG.

**Errors:** [44](errors.md#error-44) the clipboard holds no picture.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT Clipboard to picture():P`

### CT PICTURE TO CLIPBOARD

`CT PICTURE TO CLIPBOARD (picture)`

Puts a picture on the system clipboard as PNG.

| Parameter | Type | Description |
|---|---|---|
| `picture` | Picture | Picture to copy (converted to PNG if needed) |

**Difference from the legacy plugin:** Writes PNG to the system clipboard.

**Errors:** [8](errors.md#error-8) picture empty, undecodable, or could not be written to the clipboard.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT PICTURE TO CLIPBOARD(&P)`
<!-- END reference -->
