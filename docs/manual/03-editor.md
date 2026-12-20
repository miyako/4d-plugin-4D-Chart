# The interactive editor

![](images/art/editor.webp)

A chart area on a form is a small drawing editor. Users can select and move objects, change a
chart's type and options, edit axes, titles and legends in dialog panels, write and style text,
draw shapes, insert field references and print. Everything the editor does is also available
to code, through `CT DO COMMAND` and the other commands.

![The editor: menu bar, tool row, and the document with a selected chart](images/editor/editor-overview.png)

From top to bottom, an area shows:

- the **menu bar** (File, Edit, Chart, Object, Database, Arrange), display item 1;
- the **tool row**: the object tools (display item 3), the chart tools (display item 2) and
  the Undo and Redo buttons; on a narrow area the buttons wrap onto more rows;
- the **rulers**, when display item 9 is on;
- the **document**: a white page on a grey background. Scroll it with the mouse wheel.

The area follows the system's light or dark appearance and draws sharply on high-resolution
displays. In the Form editor it shows a sample column chart.

## Menus

Menu items are enabled only when they apply: most need a selection, chart items need a
selected chart, and the database items need a project with tables. Items that open a dialog
panel end with "...". The number after each item is the command number for `CT DO COMMAND`
and `CT MENU STATUS`.

| ![File menu](images/editor/menu-file.png) | ![Edit menu](images/editor/menu-edit.png) |
|---|---|

**File**

| Item | Command | What it does |
|---|---|---|
| New | 1001 | Removes every object; the settings stay. |
| Open... | 1002 | Opens a `.4dct` document, or a PNG or SVG made by the plugin, chosen with 4D's file dialog. |
| Import... | 1013 | Like Open, but adds the file's objects to the document. |
| Save | 1003 | Saves the document's objects to its file (Save as the first time). The document's settings (size, display items, alerts, page setup) are not saved; see the note below. |
| Save as... | 1004 | Saves the document's objects as a `.4dct` file. |
| Save as Template | 1006 | Makes the document the template of every area with this name ([Templates](#templates)). |
| Export... | 1015 | Writes the document as PNG, JPEG, PDF or SVG, by the extension chosen. |
| Export selection as... | 1014 | The same, for the selected objects only. |
| Go to Full Window | 1012 | Opens the document in a resizable window; there the item reads **Return to Form**. |
| Page Setup... | 1008 | 4D's page setup dialog; the paper, orientation and margins are stored in the document. |
| Print... | 1009 | Prints the document, with the print dialog. |
| Print Merge... | 1010 | Prints one page per record ([Print merge](#print-merge)). |

In this version, File > Save and Save as write the objects with the default document settings.
To keep the settings too, save from code with `CT SAVE DOCUMENT(area; path; ""; -2)`.

**Edit**

| Item | Command | What it does |
|---|---|---|
| Undo, Redo | 2001, — | Undoes or redoes the last change (Redo has no command number). |
| Cut, Copy, Paste | 2003, 2004, 2005 | Copy whole objects within the plugin; Paste places them 10 points down and right. |
| Clear | 2006 | Deletes the selected objects. |
| Duplicate | 2007 | Copies the selected objects in place, offset by 10 points. |
| Select All | 2009 | Selects every object, or every character of the text being edited. |
| Properties... | 2011 | The [Properties panel](#properties): alerts, print order, document size. |
| Display ▸ | 17001–17005 | Shows or hides Menu Bar, Object Tools, Chart Tools, Scroll Bars and Rulers. |

The Edit menu shows the usual shortcuts (Ctrl+Z, Ctrl+X and so on). In a 4D application, Undo,
Redo, Cut, Copy, Paste, Clear and Select All also work from 4D's own Edit menu and its shortcuts
while the area has the focus.

| ![Chart menu](images/editor/menu-chart.png) | ![Object menu](images/editor/menu-object.png) |
|---|---|

**Chart**

| Item | Command | What it does |
|---|---|---|
| New chart... | 4002 | A chart from the records of a table ([New chart from records](#new-chart-from-records)). |
| 2D ▸ | 12001–12008 | Area, Column, Line, Scatter, Pie, Picture, Polar, XY: changes the selected chart's type. |
| 3D ▸ | 13001–13006 | Column, Line, Area, Surface, Triangle, Spike. |
| Options... | 4010 | The [Options panel](#options) of the selected chart. |
| Axis ▸ | 14001–14003 | The [Axis panel](#axis) of the category axis, the values axis (the series axis of a 3D chart) and the values axis of a 3D chart. |
| Grid lines ▸ | 15001–15003 | Shows or hides the major grid of each axis. |
| Titles ▸ | 16001–16003 | The [Titles panel](#titles) of each axis. |
| Legends..., Values..., Tips... | 4007, 4009, 4017 | The [Legends](#legends), [Values](#values) and [Tips](#tips) panels. |
| View... | 4012 | The [View panel](#view) of a 3D chart. |
| Legend, Values | — | Show or hide the legend and the value labels. |

**Object**

| Item | Command | What it does |
|---|---|---|
| Fill color ▸, Line color ▸ | 19001–19256, 21001–21256 | A palette of the 256 indexed colours. |
| Fill pattern ▸ | 18001–18036 | None, Background, Solid, Pattern 4 to 36. |
| Line width ▸ | 22001–22006 | 0.25, 1, 2, 4 or 6 points, or Other Width... (0 to 100 points). |
| Arrowheads ▸ | 23001–23004 | None, Start, End, Both, for lines. |
| Round corners | 5010 | Rounds or squares the corners of a selected rectangle. |
| Text style ▸ | 9001–9006, 11001–11003 | Plain, Bold, Italic, Underline, Outline, Shadow; Left, Center, Right. |
| Size ▸ | 8001–8010 | 9 to 72 points, or Other Size... (1 to 1000 points). |

Fonts (7001 and up), text colours (10001–10256) and line patterns (20001–20036) have command
numbers but no menu: use them from code with `CT DO COMMAND`, or set attributes with
`CT SET TEXT ATTRIBUTES` and `CT SET LINE ATTRIBUTES`.

| ![Database menu](images/editor/menu-database.png) | ![Arrange menu](images/editor/menu-arrange.png) |
|---|---|

**Database** and **Arrange**

| Item | Command | What it does |
|---|---|---|
| Paste Field... | 6001 | Inserts a field reference ([References](#field-and-expression-references)). |
| Format... | 6002 | The display format of the highlighted reference. |
| Reference | 6003 | Makes the highlighted text an expression reference (a project method name). |
| Unreference | 6004 | Turns the highlighted references into plain text. |
| Show Values / Show References | 6006 | Shows references as their values or as their names. |
| Bring to Front, Send to Back, Move Forward, Move Backward | 24001–24004 | Change the drawing order. |
| Align Objects... | 24006 | The [Align Objects panel](#align-objects), for two or more objects. |
| Group, Ungroup | 24008, 24009 | Make one object of several, or split a group. |

## Tools

- **Select**: select, move and resize.
- **Text, Line, Rect, Round, Oval**: drag a frame to draw the object; a click gives a default
  frame (except Line, which needs a drag). Text starts editing at once. After one object the tool goes back to Select.
- **Polygon**: click each corner; double-click the last one. Escape cancels.
- **Column, Line, Area, Pie, XY, Polar, 3D**: change the selected chart's type (3D is a 3D
  column chart). New charts come from Chart > New chart... or from code.
- **Undo, Redo.**

## Selecting, moving and resizing

- Click an object to select it; Shift-click adds or removes it. Drag on empty space to select
  every object inside the rectangle.
- Drag a selected object to move the whole selection. Drag one of the eight handles to resize
  it (at least 4 × 4 points).
- Arrow keys move the selection by one point, ten with Shift. Delete or Backspace clears it.
- A click on a chart also selects the **part** under the pointer (a series, the legend, an
  axis...); it is outlined in orange, and `CT GET CHART PART` returns it.
- Double-click a text object to edit it. Tab and Shift-Tab move the focus to the next or
  previous object of the form.

There is no context menu, zoom or snapping grid.

## Dialog panels

The editor's dialogs are panels drawn inside the area, one at a time. A panel works on a copy:
**OK** (or Return) applies everything as one undo step, **Cancel** (or Escape) discards it. When
a value is out of range, the panel stays open and shows the error. `CT DO COMMAND` opens the same
panels from code and returns while the panel is still open.

### Options

![Options panel](images/editor/panel-options.png)

The selected chart's own options (they depend on the type: orientation, stacking, overlap and
gap for columns, start angle for a pie...), then **More options** for every type: colour palette,
logarithmic values axis, line shape, point markers, trend line and its period, pie hole and
leader lines, column corner radius. Area, column, line and scatter charts with several series also get a table to put series
on the second values axis, or to draw them as lines over the columns. The options are described
in [Charts](04-chart-types.md#options).

### Axis

![Axis panel](images/editor/panel-axis.png)

For the values axis (and the X axis of an XY chart), the **Scale**: minimum, maximum, major and
minor unit, each automatic or fixed. For every axis: major and minor tick marks (none, inside,
outside, cross), reverse order, major and minor grid lines, and the labels' position,
orientation and number format.

### Titles

![Titles panel](images/editor/panel-titles.png)

The axis title's text, position (none, top, left, bottom, right) and orientation.

### Legends

![Legends panel](images/editor/panel-legends.png)

Show the legend; series in a column; reverse order; key after the label; and its location:
one of eight places around the plot, or an offset from the chart's top-left corner.

### Values

![Values panel](images/editor/panel-values.png)

Value labels: position (outside or inside the bar, on the left or right...), what they show
(value, percentage, category, or a combination), orientation and number format.

### Tips

![Tips panel](images/editor/panel-tips.png)

Hover tips: off, always, or on request (with Ctrl or Command held). When on, the tip shows the
name of the series under the pointer (on pie charts it does not name the slice correctly). The other settings of the panel are stored with the chart.

### View

![View panel](images/editor/panel-view.png)

The rotation and elevation of a 3D chart, from 0 to 90 degrees.

### Properties

![Properties panel](images/editor/panel-properties.png)

The print order, the two alerts ([Alerts](#alerts)) and the document size in points (up to 3500).

### Align Objects

![Align Objects panel](images/editor/panel-align.png)

Aligns the selected objects' left edges, centres or right edges, and top edges, centres or
bottom edges.

### Other Size and Other Width

A single number: a text size from 1 to 1000 points, or a line width from 0 to 100 points.

## Rulers and display items

![Rulers](images/editor/editor-rulers.png)

`CT SET DISPLAY` and Edit > Display show or hide parts of an area on a form:

| Item | What | Default |
|---|---|---|
| 1 | Menu bar | shown |
| 2 | Chart tools | shown |
| 3 | Object tools | shown |
| 6 | Scroll bars (stored; the area scrolls with the mouse wheel) | shown |
| 9 | Rulers | hidden |

Rulers run along the top and left of the document, in inches in English and in centimetres in
the other languages. They shade the extent of the selection and mark the pointer. They are not
printed or exported. Hiding items 1, 2 and 3 gives the whole area to the document.

<!-- BEGIN sample manual_editor_setup -->
<a id="sample-editor-setup"></a>

```4d
// On Load: a lighter editor for end users
CT SET DISPLAY(chartArea; 3; 0)  // hide the object tools
CT SET DISPLAY(chartArea; 9; 1)  // show the rulers
CT SET AREA PROPERTY(chartArea; 100; 2)  // the interface in Japanese
CT SET PROPERTIES(chartArea; 0; 0; -1; 1)  // no alert before a chart type change
CT EXPERT MODE(chartArea; 1)
CT EXPERT COMMAND(chartArea; 1006; 1)  // disable File > Save as Template
CT SET ENTERABLE(chartArea; 1; 1)  // enterable, never shown as a button
```
<!-- END sample -->

## Text objects and character styles

![Editing text: the highlighted characters are italic, "12%" is bold and blue](images/editor/text-styles.png)

Draw a text object with the Text tool, or double-click one to edit it. While editing:

- type to insert; Return starts a new line; Backspace and Delete remove characters;
- click to place the caret, drag or Shift-click to highlight; Left, Right, Home and End move
  the caret (Home and End go to the start and end of the whole text), with Shift to highlight;
- Escape, or a click outside the text, ends editing.

Text wraps to the object's width. Every language works, including input methods for Japanese,
Chinese and Korean: the text being composed is shown underlined at the caret, and only the
committed text enters the document.

**Character styles.** With characters highlighted, the Text style and Size items of the Object
menu apply to those characters only; otherwise they apply to the whole selected objects.
Justification is always the whole object's. Text typed after a character takes that character's
style. From code, `CT SET TEXT ATTRIBUTES` with scope -3 styles the highlighted characters of the
text being edited, and `CT SET HIGHLIGHT` sets the highlight; other scopes style whole objects:

<!-- BEGIN sample manual_text_styles -->
<a id="sample-text-styles"></a>

```4d
var $area; $text; $font; $size; $style; $color; $justification : Integer
$area:=CT New offscreen area
$text:=CT Draw text($area; 20; 20; 400; 60; "Sales rose 12% in Q4")
CT SET TEXT ATTRIBUTES($area; $text; -1; 16; 0; -1; -1)  // the whole object: 16 points, plain
CT GET TEXT ATTRIBUTES($area; $text; $font; $size; $style; $color; $justification)
```
<!-- END sample -->

## Alerts

Two alerts protect users from losing work. They apply to what users choose in the area (menus
and tools), never to `CT DO COMMAND`, and they are on by default:

- **Chart type change alert** (`changeAlert`): before a chart's type changes, "Change the chart
  type to ...?" with **Continue** and **Cancel**.
- **Alert before discarding changes** (`saveAlert`): before New or Open replaces a document with
  unsaved changes, with **Save**, **Don't Save** and **Cancel**.

Turn them on or off in the Properties panel or with `CT SET PROPERTIES`. Closing a form is not
stopped by the alert: save the document in code if it matters.

## Database features

### Field and expression references

![References in a text object, shown by name](images/editor/database-references.png)

A text object can contain **references**: a field, shown as `«[Sales]region»`, or an
expression, a project method whose result is shown. Database > Show Values (6006) shows their
values instead, from the current record; the item then reads Show References. Values are
refreshed when the mode changes, when a form loads a record and for each record of a print merge.

- **Paste Field...** (6001) inserts a field reference at the caret, or in a new text object:

  ![Paste Field panel](images/editor/panel-paste-field.png)

- **Format...** (6002) sets the highlighted reference's display format, for example
  `$###,##0.00`; the reference then reads `«[Sales]amount; $###,##0.00»`.
- **Reference** (6003) makes the highlighted text an expression reference; **Unreference**
  (6004) turns references back into the text they show.

From code: `CT INSERT FIELD` and `CT INSERT EXPRESSION` ([Working with data](05-data.md#field-references)).

### New chart from records

![New chart panel](images/editor/panel-new-chart.png)

Chart > New chart... makes a chart from the current selection of a table: choose the table, the
chart type, the category field (equal categories grouped or not), and either one series per
numeric values field or series from a field with one values field. It does what
`CT Chart selection` and `CT Chart data` do in code.

### Print merge

![Print Merge panel](images/editor/panel-print-merge.png)

File > Print Merge... prints one page per record of a table's current selection, with the
references showing that record's values. `CT PRINT MERGE` does it from code
([Working with data](05-data.md#print-merge)).

### Templates

File > Save as Template saves the document of an area as `<area name>_` in the database folder.
From then on, every area with that name starts with that document, and its charts made from
records are rebuilt from the current selection. In client/server, templates are kept on the
server unless area properties 0 and 1 say otherwise (`CT SET AREA PROPERTY`).

## Button mode and full window

![A small area shown as a button](images/editor/button-mode.png)

An area on a form narrower than 300 points or lower than 150 points is shown as a button titled
with its variable name. Clicking it opens the document in a resizable window (Go to Full
Window), where users edit it with the full editor; File > Return to Form closes the window. Both
views show the same document. `CT SET ENTERABLE(area; 1; 1)` turns button mode off, so the
document is shown at any size; `CT SET ENTERABLE(area; 0; ...)` makes the area view-only (no menus,
tools or editing).

## Interface languages

![The editor in Japanese](images/editor/editor-japanese.png)

Menus, tools, panels, alerts and `CT MENU STATUS` names are in English, Japanese, French, German
or Spanish. An area follows 4D's language unless area property 100 chooses one:
`CT SET AREA PROPERTY(area; 100; code)` with 0 to follow 4D, 1 English, 2 Japanese, 3 French,
4 German, 5 Spanish. With area -1 it applies to the areas created afterwards. The non-English
texts are drafts awaiting review by native speakers.

## Driving the editor from code

`CT DO COMMAND` runs any menu item by its number, and `CT MENU STATUS` tells whether it is
available, checked, and what it is called:

<!-- BEGIN sample manual_menu_status -->
<a id="sample-menu-status"></a>

```4d
var $checked; $available : Integer
var $name : Text
CT MENU STATUS(chartArea; $checked; 6006; $available; $name)  // Database > Show Values
// $name is the item's text in the area's language; $available is 1 when it can be chosen
CT DO COMMAND(chartArea; 6006)  // switch the references to their values
```
<!-- END sample -->

- `CT ON MENU(area; method)` sends the commands users choose to your method instead of running
  them; the method receives the area and the command number, and can run it with
  `CT DO COMMAND`.
- `CT EXPERT MODE` and `CT EXPERT COMMAND` disable chosen commands.
- `CT ON EVENT` and `CT EVENT FILTER` call a method when users act in the area:

<!-- BEGIN sample manual_events -->
<a id="sample-events"></a>

```4d
// On Load: send selection changes and double-clicks of the area to a project method
CT EVENT FILTER(chartArea; 1024+2048)  // 1024 selection changed, 2048 double-click
CT ON EVENT("chart_event")  // called with the area, the event and two more parameters
```
<!-- END sample -->

| Event | Code |
|---|---|
| The area is first drawn | 1 |
| Activated, deactivated | 4, 8 |
| Object created, deleted | 16, 32 |
| Click with Ctrl (Windows) or Command (macOS) | 64 |
| Object moved, resized | 128, 256 |
| Selection changed | 1024 |
| Double-click | 2048 |

The filter is the sum of the events you want; it is 0 at first, so no event is sent until you
set one. `CT Last event` returns the last event of an area.

## Undo

Every menu command, panel, move, resize, nudge and new object is one step; up to 100 steps are
kept. File > Open, `CT NEW DOCUMENT` and loading a template clear the history. Typing in a text object,
the display items and most changes made by other commands from code are not undo steps of
their own; the menu commands run with `CT DO COMMAND` are, except Display and Show Values.
