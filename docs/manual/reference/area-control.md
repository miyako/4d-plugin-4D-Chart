# Area control

Commands that control how an area behaves: running menu commands, reading menu status, events, errors, expert mode, what the area displays, document size and area properties.

<!-- BEGIN reference -->
| Command | Summary |
|---|---|
| [CT DO COMMAND](#ct-do-command) | Runs a menu or tool command in an area as if the user chose it. |
| [CT MENU STATUS](#ct-menu-status) | Reports whether a command is available and checked, and its menu name, for an area. |
| [CT ON ERROR](#ct-on-error) | Installs a project method called whenever a CT command ends with a non-zero error. |
| [CT ON EVENT](#ct-on-event) | Installs a project method called for user events in areas on forms, subject to each area's CT EVENT FILTER. |
| [CT ON MENU](#ct-on-menu) | Installs a project method that receives the menu and toolbar commands the user chooses in an area, instead of the area running them. |
| [CT Error](#ct-error) | Returns the error code left by the last CT command in the current process, and optionally its message. |
| [CT EVENT FILTER](#ct-event-filter) | Chooses which user events of an area are passed to the CT ON EVENT method. |
| [CT EXPERT COMMAND](#ct-expert-command) | Marks a command as disabled (or enabled again) for when the area is in expert mode. |
| [CT EXPERT MODE](#ct-expert-mode) | Turns expert mode on or off for an area, or reads it; in expert mode the commands disabled with CT EXPERT COMMAND are unavailable. |
| [CT Last event](#ct-last-event) | Returns the code of the last user event that occurred in an area. |
| [CT SET ENTERABLE](#ct-set-enterable) | Sets whether the user can edit an area's document, and whether a small area on a form is shown as a button. |
| [CT Get display](#ct-get-display) | Returns whether an interface element of an area is shown. |
| [CT SET DISPLAY](#ct-set-display) | Shows, hides or toggles an interface element of an area. |
| [CT GET DOCUMENT SIZE](#ct-get-document-size) | Returns the width and height of an area's document. |
| [CT SET DOCUMENT SIZE](#ct-set-document-size) | Sets the width and height of an area's document. |
| [CT GET PROPERTIES](#ct-get-properties) | Returns an area's document properties. |
| [CT SET PROPERTIES](#ct-set-properties) | Sets an area's document properties: print order and the user alerts. |
| [CT GET AREA PROPERTY](#ct-get-area-property) | Returns one area property: template location (client/server) or interface language. |
| [CT SET AREA PROPERTY](#ct-set-area-property) | Sets one area property: template location (client/server) or interface language. |

### CT DO COMMAND

`CT DO COMMAND (area; command)`

Runs a menu or tool command in an area as if the user chose it.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `command` | Longint | Command number. Tools 1-7 (1 pointer, 2 text, 3 line, 4 rectangle, 5 round rectangle, 6 oval, 7 polygon). File: 1001 New, 1002 Open, 1003 Save, 1004 Save as, 1006 Save as Template, 1008 Page Setup, 1009 Print, 1010 Print Merge, 1012 Go to Full Window / Return to Form, 1013 Import, 1014 Export selection as, 1015 Export. Edit: 2001 Undo, 2003 Cut, 2004 Copy, 2005 Paste, 2006 Clear, 2007 Duplicate, 2009 Select All, 2011 Properties. Chart: 4002 New chart, 4007 Legends, 4009 Values, 4010 Options, 4012 View (3D), 4014 Update (accepted; does nothing), 4017 Tips. 5010 Round corners (rectangles toggle between square and 8-pt corners). Database: 6001 Paste Field, 6002 Format, 6003 Reference, 6004 Unreference, 6006 Show Values/Show References toggle. Text: 7000+n font number n, 8001-8009 sizes 9,10,12,14,18,24,36,48,72, 8010 Other Size, 9001-9006 Plain, Bold, Italic, Underline, Outline, Shadow (toggles), 10001-10256 text colour index 1-256, 11001-11003 justify left/center/right. Chart type: 12001-12008 2D Area, Column, Line, Scatter, Pie, Picture, Polar, XY; 13001-13006 3D Column, Line, Area, Surface, Triangle, Spike. 14001-14003 Axis dialogs, 15001-15003 toggle major grid lines, 16001-16003 Titles dialogs (second item = values axis of a 2D chart, series axis of a 3D chart; third item 3D only). 17001-17005 toggle Menu Bar, Object Tools, Chart Tools, Scroll Bars, Rulers. Object: 18001-18036 fill pattern 1-36, 19001-19256 fill colour index, 20001-20036 line pattern 1-36, 21001-21256 line colour index, 22001-22005 line width 0.25, 1, 2, 4, 6 pt, 22006 Other Width, 23001-23004 arrows none/start/end/both (lines only). Arrange: 24001 Bring to Front, 24002 Send to Back, 24003 Move Forward, 24004 Move Backward, 24006 Align Objects, 24008 Group, 24009 Ungroup. |

- Commands with a dialog (1010, 2011, 4002, 4007, 4009, 4010, 4012, 4017, 6001, 6002, 8010, 14001-14003, 16001-16003, 22006, 24006) open a panel in an area shown on a form and return while it is open; OK applies it as one undo step.
- Text font/size/style/colour items act on the highlighted characters when text is being edited, otherwise on all selected objects.
- File commands use 4D's Select document dialog; Save writes the native .4dct format, Export writes PNG, JPEG, PDF or SVG by the chosen extension; Import appends.
- 1001 New empties the document but keeps its settings and is undoable (unlike CT NEW DOCUMENT).
- Commands run here never show the change/save alerts set by CT SET PROPERTIES.
- Paste Field, New chart and Print Merge need database tables.
- CT EXPERT COMMAND does not block the file commands (1002-1004, 1013-1015) or 1012 when run from here.

**Difference from the legacy plugin:** File > Save as Template (1006) saves the document of an area on a form as its template, "<area name>_" in the database folder (or on the server, see CT SET AREA PROPERTY); every new area of that name on a form starts with it, ahead of the default area, and its charts made from records are updated (error 4 for offscreen areas). File > Open (1002), Save (1003; Save as when the area has no document yet), Save as (1004), Import (1013, appended), Export (1015) and Export selection as (1014; error 15 with nothing selected) ask for the file with 4D's Select document (error 20 when cancelled): Open and Import read the native format or a PNG/SVG with an embedded document, Save writes the native format (.4dct), Export writes PNG, JPEG, PDF or SVG by the extension chosen. File > Page Setup (1008) shows 4D's page setup dialog (PRINT SETTINGS(1)) and stores the paper, orientation and margins in the document, whose size becomes the printable area (undoable; error 20 when cancelled); File > Print (1009) prints as CT PRINT with the dialog; 6006 switches Show Values / Show References (the menu item names the mode it switches to, as in the CT PRINT MERGE example); Go to Full Window (1012) opens the document of an area on a form in a resizable modal window (a form of an internal component in the plugin bundle) and returns when it closes; in that window the item reads Return to Form and closes it (error 4 for offscreen areas, or when another full window is open). Other Size (8010), Other Width (22006), Properties (2011), Options (4010), Axis (14001-14003), Titles (16001-16003), Legends (4007), Values (4009), Tips (4017), View (4012, 3D charts) and Align Objects (24006, two or more objects) open a dialog panel in an area shown on a form and return while it is open; OK applies it as one undo step (error 4 for an offscreen area, or without a selected chart). The second Axis, Grid Lines and Titles item is the values axis of a 2D chart and the series axis of a 3D one; the third is for 3D charts. Print Merge (1010: Create Merge Selection), New chart (4002: chart type, table, category and values fields, from the table's current selection), Paste Field (6001: a field reference at the caret, or in a new text object) and Format (6002: the highlighted reference's display format) are panels too; Reference (6003) makes the highlighted text an expression reference and Unreference (6004) turns the highlighted references into the text they show. Paste Field, New chart and Print Merge are unavailable without tables.

**Errors:** [1](errors.md#error-1) invalid area (dialog commands and 1012 report 4 instead); [3](errors.md#error-3) unknown command number; [4](errors.md#error-4) command unavailable now: nothing selected or nothing to undo, a dialog, full-window or template command on an offscreen area, a command disabled with CT EXPERT COMMAND while expert mode is on, or a dialog/file/print command called in a preemptive process; [15](errors.md#error-15) Export selection as (1014) with nothing selected; [17](errors.md#error-17) file could not be read or written, or is not a 4D Chart document or supported picture; [18](errors.md#error-18) Open/Import: document version no longer supported; [19](errors.md#error-19) Open/Import: document from a later version; [20](errors.md#error-20) file, Page Setup or print dialog cancelled; [59](errors.md#error-59) Print (1009): no printer or print system available.

**Thread-safe:** yes. **4D syntax:** `CT DO COMMAND(&L;&L)`

**In the manual's samples:** [menu status](../03-editor.md#sample-menu-status), [gallery](../04-chart-types.md#sample-gallery), [field reference](../05-data.md#sample-field-reference)

### CT MENU STATUS

`CT MENU STATUS (area; checked; command; available; name)`

Reports whether a command is available and checked, and its menu name, for an area.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `checked` | Integer (output) | Output: 1 if the command is currently checked (current tool, current chart type, grid shown, display item shown, Show Values on), else 0 |
| `command` | Longint | Command number, as for CT DO COMMAND |
| `available` | Integer (output) | Output: 1 if CT DO COMMAND could run it now, else 0 |
| `name` | String (output) | Output: the menu item name in the area's interface language (see CT SET AREA PROPERTY 100); empty for unknown numbers |

- An unknown command number reports 0/0/"" without an error.
- For 6006 the name is the mode it switches to (Show Values or Show References).
- A command disabled with CT EXPERT COMMAND reports 0 while expert mode is on.

**Difference from the legacy plugin:** Menu names are in the area's interface language (English, Japanese, French, German or Spanish; see CT SET AREA PROPERTY); unavailable commands report 0. Extension: 12009 and up choose the extension chart types (docs/chart-extensions.md), unavailable when the selected chart's data doesn't fit the type.

**Errors:** [1](errors.md#error-1) invalid area (outputs 0, 0, "").

**Thread-safe:** yes. **4D syntax:** `CT MENU STATUS(&L;&L;&L;&L;&T)`

**In the manual's samples:** [menu status](../03-editor.md#sample-menu-status)

### CT ON ERROR

`CT ON ERROR (method)`

Installs a project method called whenever a CT command ends with a non-zero error.

| Parameter | Type | Description |
|---|---|---|
| `method` | String | Project method name; empty string removes the error method |

- The method receives the error code as $1 (Longint).
- It is not called again for errors raised while it is running.
- One error method for all processes; the command itself resets CT Error to 0.

**Thread-safe:** yes. **4D syntax:** `CT ON ERROR(&T)`

### CT ON EVENT

`CT ON EVENT (method)`

Installs a project method called for user events in areas on forms, subject to each area's CT EVENT FILTER.

| Parameter | Type | Description |
|---|---|---|
| `method` | String | Project method name; empty string removes the event method |

- The method receives $1 area reference, $2 event code, $3 -1, $4 0 (all Longint).
- Event codes: 1 area created (first drawn), 4 activated, 8 deactivated, 16 object created, 32 object deleted, 64 click with the Command modifier, 128 moved, 256 resized, 1024 selection changed, 2048 double-click.
- No events are delivered until CT EVENT FILTER enables them (default filter 0).
- One event method for all areas; resets CT Error to 0.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT ON EVENT(&T)`

**In the manual's samples:** [events](../03-editor.md#sample-events)

### CT ON MENU

`CT ON MENU (area; method)`

Installs a project method that receives the menu and toolbar commands the user chooses in an area, instead of the area running them.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |
| `method` | String | Project method name; empty string restores normal handling |

- The method receives $1 area reference and $2 command number (see CT DO COMMAND); it can run the command itself with CT DO COMMAND.
- If the method cannot be found the command is carried out normally.
- Set per area.

**Errors:** [1](errors.md#error-1) invalid area.

**Thread-safe:** no, run it in a cooperative process. **4D syntax:** `CT ON MENU(&L;&T)`

### CT Error

`CT Error (message) → Integer`

Returns the error code left by the last CT command in the current process, and optionally its message.

| Parameter | Type | Description |
|---|---|---|
| `message` | String (output) | Optional output: text of the error (empty for 0, "Unknown error." for unlisted codes) |

**Returns** (Integer): Error code (0 = no error); see _errors

- Every CT command sets the code, 0 on success, so read it right after the command of interest.
- Errors are kept per 4D process.

**Thread-safe:** yes. **4D syntax:** `CT Error(&T):L`

**In the manual's samples:** [errors](../02-concepts.md#sample-errors)

### CT EVENT FILTER

`CT EVENT FILTER (area; filter)`

Chooses which user events of an area are passed to the CT ON EVENT method.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `filter` | Longint | Sum of event codes to deliver: 1 area created, 4 activated, 8 deactivated, 16 object created, 32 object deleted, 64 Command-modifier click, 128 moved, 256 resized, 1024 selection changed, 2048 double-click; -1 all; 0 none (default) |

- CT Last event records the last event whatever the filter (except event 1).
- Stored in the document.

**Errors:** [1](errors.md#error-1) invalid area.

**Thread-safe:** yes. **4D syntax:** `CT EVENT FILTER(&L;&L)`

**In the manual's samples:** [events](../03-editor.md#sample-events)

### CT EXPERT COMMAND

`CT EXPERT COMMAND (area; command; status)`

Marks a command as disabled (or enabled again) for when the area is in expert mode.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `command` | Longint | Command number, as for CT DO COMMAND |
| `status` | Integer | Non-zero: disable the command in expert mode; 0: enable it again |

- Has an effect only while CT EXPERT MODE is on: the command is then reported unavailable by CT MENU STATUS and greyed in the area's toolbar and menus, and CT DO COMMAND returns error 4 for it (except the file commands 1002-1004, 1013-1015 and 1012).
- Stored in the document.

**Difference from the legacy plugin:** Applies to commands reachable through the area toolbar and CT DO COMMAND.

**Errors:** [1](errors.md#error-1) invalid area.

**Thread-safe:** yes. **4D syntax:** `CT EXPERT COMMAND(&L;&L;&L)`

**In the manual's samples:** [editor setup](../03-editor.md#sample-editor-setup)

### CT EXPERT MODE

`CT EXPERT MODE (area; mode)`

Turns expert mode on or off for an area, or reads it; in expert mode the commands disabled with CT EXPERT COMMAND are unavailable.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `mode` | Integer | 1 (any non-zero) on, 0 off; pass a variable holding -1 to receive the current mode (0 or 1) in it |

- Default 0 (off). Stored in the document.

**Errors:** [1](errors.md#error-1) invalid area.

**Thread-safe:** yes. **4D syntax:** `CT EXPERT MODE(&L;&L)`

**In the manual's samples:** [editor setup](../03-editor.md#sample-editor-setup)

### CT Last event

`CT Last event (area) → Longint`

Returns the code of the last user event that occurred in an area.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference. |

**Returns** (Longint): Event code (4 activated, 8 deactivated, 16 object created, 32 object deleted, 64 Command-modifier click, 128 moved, 256 resized, 1024 selection changed, 2048 double-click), or 0 if none

- Recorded regardless of CT EVENT FILTER.
- Offscreen areas have no user events and return 0.

**Errors:** [1](errors.md#error-1) invalid area (returns 0).

**Thread-safe:** yes. **4D syntax:** `CT Last event(&L):L`

### CT SET ENTERABLE

`CT SET ENTERABLE (area; mode; buttonMode)`

Sets whether the user can edit an area's document, and whether a small area on a form is shown as a button.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `mode` | Integer | 1 (non-zero) enterable (default), 0 view only: clicks in the document do not edit objects |
| `buttonMode` | Integer | 0 (default): an area on a form narrower than 300 or shorter than 150 points is shown as a button titled with the area's name, which opens Go to Full Window; any other value: always show the document |

- Stored in the document.

**Difference from the legacy plugin:** With buttonMode 0 (the default), an area on a form smaller than 300 x 150 is shown as a button titled with its variable name; a click opens Go to Full Window (see CT DO COMMAND 1012). buttonMode 1 shows the document at any size.

**Errors:** [1](errors.md#error-1) invalid area.

**Thread-safe:** yes. **4D syntax:** `CT SET ENTERABLE(&L;&L;&L)`

**In the manual's samples:** [editor setup](../03-editor.md#sample-editor-setup)

### CT Get display

`CT Get display (area; item) → Integer`

Returns whether an interface element of an area is shown.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `item` | Integer | Display item: 1 menu bar, 2 chart tools, 3 object tools, 6 scroll bars, 9 rulers (menu bar and tools are the area toolbar) |

**Returns** (Integer): 1 shown, 0 hidden

- Defaults: items 1, 2, 3 and 6 shown, rulers (9) hidden.

**Difference from the legacy plugin:** See CT SET DISPLAY.

**Errors:** [1](errors.md#error-1) invalid area; [62](errors.md#error-62) invalid display item (returns 0).

**Thread-safe:** yes. **4D syntax:** `CT Get display(&L;&L):L`

### CT SET DISPLAY

`CT SET DISPLAY (area; item; displayCode)`

Shows, hides or toggles an interface element of an area.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `item` | Integer | Display item: 1 menu bar, 2 chart tools, 3 object tools, 6 scroll bars, 9 rulers (menu bar and tools are the area toolbar) |
| `displayCode` | Integer | 0 hide, 1 show, 2 toggle |

- Rulers are drawn along the top and left (inches for English, centimetres for other interface languages) and are not printed or exported.
- Commands 17001-17005 of CT DO COMMAND toggle the same items.

**Difference from the legacy plugin:** Menu bar, chart tools and object tools map to the area toolbar. Rulers (item 9) are drawn along the top and left of the document, in inches for English and centimetres for the other interface languages; they are not printed or exported. Edit > Display toggles items 1, 2, 3, 6 and 9 (17001-17005).

**Errors:** [1](errors.md#error-1) invalid area; [62](errors.md#error-62) invalid display item.

**Thread-safe:** yes. **4D syntax:** `CT SET DISPLAY(&L;&L;&L)`

**In the manual's samples:** [form area](../01-getting-started.md#sample-form-area), [editor setup](../03-editor.md#sample-editor-setup)

### CT GET DOCUMENT SIZE

`CT GET DOCUMENT SIZE (area; width; height)`

Returns the width and height of an area's document.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `width` | Real (output) | Output: width in points |
| `height` | Real (output) | Output: height in points |

- Default size 588 x 768 points; Page Setup sets it to the printable area of the paper.

**Errors:** [1](errors.md#error-1) invalid area (outputs -32000).

**Thread-safe:** yes. **4D syntax:** `CT GET DOCUMENT SIZE(&L;&8;&8)`

### CT SET DOCUMENT SIZE

`CT SET DOCUMENT SIZE (area; width; height)`

Sets the width and height of an area's document.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `width` | Real | Width in points, >0 and <=3500; -1 leaves it unchanged |
| `height` | Real | Height in points, >0 and <=3500; -1 leaves it unchanged |

**Errors:** [1](errors.md#error-1) invalid area; [51](errors.md#error-51) a size <=0 or above 3500.

**Thread-safe:** yes. **4D syntax:** `CT SET DOCUMENT SIZE(&L;&8;&8)`

**In the manual's samples:** [errors](../02-concepts.md#sample-errors), [objects](../02-concepts.md#sample-objects), [gallery](../04-chart-types.md#sample-gallery), [chartkit errors](../07-chartkit.md#sample-chartkit-errors)

### CT GET PROPERTIES

`CT GET PROPERTIES (area; printOrder; changeAlert; hotlinkType; saveAlert)`

Returns an area's document properties.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `printOrder` | Integer (output) | Output: stored print order value (default 0) |
| `changeAlert` | Integer (output) | Output: 1 if an alert is shown before the user changes a chart's type (default 1), 0 otherwise |
| `hotlinkType` | Integer (output) | Output: always -1 (hot links are not implemented) |
| `saveAlert` | Integer (output) | Output: 1 if New/Open ask to save unsaved changes (default 1), 0 otherwise |

**Difference from the legacy plugin:** Values are stored and returned. In an area on a form, changeAlert asks Continue or Cancel before the user changes the selected chart's type, and saveAlert asks Save, Don't Save or Cancel before New or Open replaces unsaved changes. Commands run by CT DO COMMAND show no alert. A form closing is not stopped: save the document in code or in a Picture field.

**Errors:** [1](errors.md#error-1) invalid area (outputs -32000).

**Thread-safe:** yes. **4D syntax:** `CT GET PROPERTIES(&L;&L;&L;&L;&L)`

### CT SET PROPERTIES

`CT SET PROPERTIES (area; printOrder; changeAlert; hotlinkType; saveAlert)`

Sets an area's document properties: print order and the user alerts.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `printOrder` | Integer | Print order value (stored and returned only); -1 no change |
| `changeAlert` | Integer | 1 ask Continue/Cancel before the user changes the selected chart's type in an area on a form, 0 no alert; -1 no change |
| `hotlinkType` | Integer | Ignored (hot links are not implemented) |
| `saveAlert` | Integer | 1 ask Save/Don't Save/Cancel before the user's New or Open replaces unsaved changes, 0 no alert; -1 no change |

- Alerts apply to commands chosen by the user in an area on a form, never to CT DO COMMAND.
- Closing a form is not stopped: save the document in code.

**Difference from the legacy plugin:** Values are stored. In an area on a form, changeAlert asks Continue or Cancel before the user changes the selected chart's type, and saveAlert asks Save, Don't Save or Cancel before New or Open replaces unsaved changes. Commands run by CT DO COMMAND show no alert. A form closing is not stopped: save the document in code or in a Picture field.

**Errors:** [1](errors.md#error-1) invalid area.

**Thread-safe:** yes. **4D syntax:** `CT SET PROPERTIES(&L;&L;&L;&L;&L)`

**In the manual's samples:** [editor setup](../03-editor.md#sample-editor-setup)

### CT GET AREA PROPERTY

`CT GET AREA PROPERTY (area; property; value)`

Returns one area property: template location (client/server) or interface language.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `property` | Integer | 0 where templates are saved, 1 where templates are loaded (1 server, 0 the client's own database folder; matters only on 4D remote); 100 interface language (0 follow 4D, 1 English, 2 Japanese, 3 French, 4 German, 5 Spanish) |
| `value` | Integer (output) | Output: the property value |

- Defaults: properties 0 and 1 are 1 (server); property 100 is 0 (follow 4D).
- Property 100 is an extension.

**Difference from the legacy plugin:** Properties 0 and 1 (where templates are saved and loaded in client/server: 0 client, 1 server) default to 1, as the 2004 reference states. Extension: property 100 is the interface language (0 follows 4D, 1 English, 2 Japanese, 3 French, 4 German, 5 Spanish).

**Errors:** [1](errors.md#error-1) invalid area (value -32000); [11](errors.md#error-11) invalid property number.

**Thread-safe:** yes. **4D syntax:** `CT GET AREA PROPERTY(&L;&L;&L)`

### CT SET AREA PROPERTY

`CT SET AREA PROPERTY (area; property; value)`

Sets one area property: template location (client/server) or interface language.

| Parameter | Type | Description |
|---|---|---|
| `area` | Longint | A 4D Chart area reference, or -1 for the default area (whose settings new areas copy). |
| `property` | Integer | 0 where templates are saved, 1 where templates are loaded (1 server, 0 the client's own database folder; matters only on 4D remote); 100 interface language (0 follow 4D, 1 English, 2 Japanese, 3 French, 4 German, 5 Spanish) |
| `value` | Integer | New value (0 or 1 for properties 0 and 1; 0-5 for property 100) |

- The language changes menu names (CT MENU STATUS), toolbar and dialogs; area -1 sets it for areas created afterwards.
- Property 100 is an extension.

**Difference from the legacy plugin:** Properties 0 and 1 choose where a remote client saves and loads templates: 1 (default) on the server, through the SDK server document routines, which keep them in the server's database folder; 0 in the client's own folder (4D Client database folder). Extension: property 100 sets the interface language (0 follows 4D's Get database localization, 1 English, 2 Japanese, 3 French, 4 German, 5 Spanish; error 52 otherwise); area -1 sets it for the areas created afterwards.

**Errors:** [1](errors.md#error-1) invalid area; [11](errors.md#error-11) invalid property number; [52](errors.md#error-52) language value outside 0-5.

**Thread-safe:** yes. **4D syntax:** `CT SET AREA PROPERTY(&L;&L;&L)`

**In the manual's samples:** [editor setup](../03-editor.md#sample-editor-setup)
<!-- END reference -->
