#!/usr/bin/env python3
"""Generate manifest.json, the C++ selector table and docs/compatibility.md from
Chart/commands.json (the command inventory extracted from the 4D Chart 2004 Language
Reference). Run with --check to verify that the generated files are current."""

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INVENTORY = ROOT / "Chart" / "commands.json"
MANIFEST = ROOT / "Chart" / "manifest.json"
TABLE = ROOT / "Chart" / "src" / "plugin" / "CommandTable.inc"
DOC = ROOT / "docs" / "compatibility.md"

AREA_NAME = "%Chart"

TOKENS = {
    "Longint": "&L", "Integer": "&L", "Real": "&8", "Text": "&T", "String": "&T", "Alpha": "&T",
    "Picture": "&P", "Date": "&D", "Array": "&Y", "Integer array": "&Y", "Longint array": "&Y",
    "Real array": "&Y",
}
RETURNS = {"Longint": "L", "Integer": "L", "Text": "T", "String": "T", "Picture": "P"}

# Commands that must run in a cooperative process: they touch records, fields, printing,
# the system clipboard, dialogs, or install methods that run from interface events.
NOT_THREAD_SAFE = {
    "CT ON EVENT", "CT ON MENU", "CT INSERT FIELD", "CT INSERT EXPRESSION", "CT AREA TO FIELD",
    "CT FIELD TO AREA", "CT Chart selection", "CT Chart data", "CT UPDATE CHART", "CT PRINT",
    "CT PRINT MERGE", "CT Clipboard to picture", "CT PICTURE TO CLIPBOARD", "CT OPEN DOCUMENT",
    "CT SAVE DOCUMENT",
}

ADAPTED = {
    "CT RGB to color": "Color longint is 0x00RRGGBB; 16-bit components are reduced to 8 bits.",
    "CT COLOR TO RGB": "Returns 8-bit components scaled to 0..65535 (value * 257).",
    "CT Index to color": "Index palette is the classic Macintosh 256-color system palette (1 = white, 256 = black).",
    "CT Color to index": "Returns the nearest index in the 256-color palette.",
    "CT Font name": "Font numbers are stable per process; 0 is the platform UI font.",
    "CT Font number": "Unknown names are registered and given a new number.",
    "CT Area to picture": "Returns PNG. The native document is embedded in a PNG text chunk so CT PICTURE TO AREA can restore it.",
    "CT PICTURE TO AREA": "Restores a document embedded by CT Area to picture; any other picture is placed as a picture object.",
    "CT Get chart picture": "Returns the chart rendered as PNG when no picture was assigned to the part.",
    "CT SAVE DOCUMENT": "Writes the versioned native format (JSON). Types: \"\" or \"4DCT\" native, \"PNG\", \"JPEG\", \"PDF\", \"SVG\" export.",
    "CT OPEN DOCUMENT": "Reads the native format, or a PNG/SVG with an embedded document. Legacy binary documents are not supported (error 17, wrong file type; see docs/legacy-formats.md).",
    "CT AREA TO FIELD": "Stores PNG with the embedded document; saveOption 2 stores the native document only.",
    "CT FIELD TO AREA": "Reads documents stored by CT AREA TO FIELD or CT Area to picture.",
    "CT INSERT FIELD": "Inserts a live reference shown as «[Table]Field» or, in Show Values mode (6006), as its value. Values are refreshed when the mode is switched, when a form loads a record and per record in CT PRINT MERGE.",
    "CT INSERT EXPRESSION": "Inserts a live reference to a project method, shown as «method» or its formatted result (see CT INSERT FIELD).",
    "CT SET TEXT ATTRIBUTES": "Scope -3 applies font, size, style and colour to the highlighted characters of the text being edited (nothing when the highlight is empty; justification is the whole object's; error 46 when no text is edited). Other scopes set the whole object, its styled characters included.",
    "CT GET TEXT ATTRIBUTES": "Scope -3 returns the first highlighted character's attributes (at a caret: the style text typed there takes) and the object's justification; error 46 when no text is edited. Other scopes return the object's own style.",
    "CT DO COMMAND": "File > Save as Template (1006) saves the document of an area on a form as its template, \"<area name>_\" in the database folder (or on the server, see CT SET AREA PROPERTY); every new area of that name on a form starts with it, ahead of the default area, and its charts made from records are updated (error 4 for offscreen areas). File > Open (1002), Save (1003; Save as when the area has no document yet), Save as (1004), Import (1013, appended), Export (1015) and Export selection as (1014; error 15 with nothing selected) ask for the file with 4D's Select document (error 20 when cancelled): Open and Import read the native format or a PNG/SVG with an embedded document, Save writes the native format (.4dct), Export writes PNG, JPEG, PDF or SVG by the extension chosen. File > Page Setup (1008) shows 4D's page setup dialog (PRINT SETTINGS(1)) and stores the paper, orientation and margins in the document, whose size becomes the printable area (undoable; error 20 when cancelled); File > Print (1009) prints as CT PRINT with the dialog; 6006 switches Show Values / Show References (the menu item names the mode it switches to, as in the CT PRINT MERGE example); Go to Full Window (1012) opens the document of an area on a form in a resizable modal window (a form of an internal component in the plugin bundle) and returns when it closes; in that window the item reads Return to Form and closes it (error 4 for offscreen areas, or when another full window is open). Other Size (8010), Other Width (22006), Properties (2011), Options (4010), Axis (14001-14003), Titles (16001-16003), Legends (4007), Values (4009), Tips (4017), View (4012, 3D charts) and Align Objects (24006, two or more objects) open a dialog panel in an area shown on a form and return while it is open; OK applies it as one undo step (error 4 for an offscreen area, or without a selected chart). The second Axis, Grid Lines and Titles item is the values axis of a 2D chart and the series axis of a 3D one; the third is for 3D charts. Print Merge (1010: Create Merge Selection), New chart (4002: chart type, table, category and values fields, from the table's current selection), Paste Field (6001: a field reference at the caret, or in a new text object) and Format (6002: the highlighted reference's display format) are panels too; Reference (6003) makes the highlighted text an expression reference and Unreference (6004) turns the highlighted references into the text they show. Paste Field, New chart and Print Merge are unavailable without tables.",
    "CT MENU STATUS": "Menu names are in the area's interface language (English, Japanese, French, German or Spanish; see CT SET AREA PROPERTY); unavailable commands report 0. Extension: 12009 and up choose the extension chart types (docs/chart-extensions.md), unavailable when the selected chart's data doesn't fit the type.",
    "CT SET ENTERABLE": "With buttonMode 0 (the default), an area on a form smaller than 300 x 150 is shown as a button titled with its variable name; a click opens Go to Full Window (see CT DO COMMAND 1012). buttonMode 1 shows the document at any size.",
    "CT SET REFNUM": "An object ID that does not exist reports error 12 (invalid object ID); the reference says the command then does nothing.",
    "CT SET LABEL ATTRIBUTES": "Axis 3 is the second values axis (an extension). Staggered (4) and Wrap around (5) apply to labels along a horizontal axis; elsewhere they draw as Normal. 3D charts use the frequency but always place labels on their default side.",
    "CT SET 3D VIEW": "Extension: rotation accepts 0-360 degrees (legacy 0-90); elevation stays 0-90. Walls and axis labels follow the rotation; Option/Alt-drag in an enterable area turns and tilts a 3D chart, one undo step per drag (docs/chart-extensions.md).",
    "CT SET CHART OPTIONS": "Extension: elements 21-40 are a block with the same meaning for every chart type (docs/chart-extensions.md); element 32 chooses the default series colour palette, elements 33-39 are 3D options (lighting, perspective, column shapes, surface colours, smoothing, contours and floor map, floor shadow). Out-of-range extension values set error 52.",
    "CT GET CHART OPTIONS": "Returns the legacy length, or 40 elements when the extension block (21-40, docs/chart-extensions.md) is set.",
    "CT SET CHART FILL ATTRIBUTES": "Extension: pattern codes 100-103 are gradient fills (docs/chart-extensions.md).",
    "CT SET CHART LINE ATTRIBUTES": "Extension: part types 10 (trend lines), 11 (waterfall connector lines), 12 (box plot median and whiskers) and 13 (pie leader lines) (docs/chart-extensions.md).",
    "CT SET AXIS ATTRIBUTES": "Extension: axis 3 is the second values axis (docs/chart-extensions.md).",
    "CT GET AXIS ATTRIBUTES": "Extension: axis 3 is the second values axis (docs/chart-extensions.md).",
    "CT SET TITLE ATTRIBUTES": "Extension: axis 3 is the second values axis (docs/chart-extensions.md).",
    "CT GET TITLE ATTRIBUTES": "Extension: axis 3 is the second values axis (docs/chart-extensions.md).",
    "CT SHOW GRID LINES": "Extension: axis 3 is the second values axis (docs/chart-extensions.md).",
    # Extension chart types (docs/chart-extensions.md, docs/PLAN-CHART-TYPES.md phases 4-5)
    "CT Chart arrays": "Extension: chart types 9 and up (docs/chart-extensions.md) read the data through a convention; data that doesn't fit sets error 29 or 30.",
    "CT SET CHART TYPE": "Extension: chart types 9 and up (docs/chart-extensions.md); data that doesn't fit the new type sets error 29 or 30 and the chart is unchanged.",
    "CT Get chart type": "Extension: returns 9 and up for the extension chart types (docs/chart-extensions.md).",
    "CT UPDATE CHART": "Extension: for the chart types 9 and up, new data that doesn't fit the type sets error 29 or 30 and the chart keeps its data.",
    "CT GET PROPERTIES": "Values are stored and returned. In an area on a form, changeAlert asks Continue or Cancel before the user changes the selected chart's type, and saveAlert asks Save, Don't Save or Cancel before New or Open replaces unsaved changes. Commands run by CT DO COMMAND show no alert. A form closing is not stopped: save the document in code or in a Picture field.",
    "CT SET PROPERTIES": "Values are stored. In an area on a form, changeAlert asks Continue or Cancel before the user changes the selected chart's type, and saveAlert asks Save, Don't Save or Cancel before New or Open replaces unsaved changes. Commands run by CT DO COMMAND show no alert. A form closing is not stopped: save the document in code or in a Picture field.",
    "CT GET AREA PROPERTY": "Properties 0 and 1 (where templates are saved and loaded in client/server: 0 client, 1 server) default to 1, as the 2004 reference states. Extension: property 100 is the interface language (0 follows 4D, 1 English, 2 Japanese, 3 French, 4 German, 5 Spanish).",
    "CT SET AREA PROPERTY": "Properties 0 and 1 choose where a remote client saves and loads templates: 1 (default) on the server, through the SDK server document routines, which keep them in the server's database folder; 0 in the client's own folder (4D Client database folder). Extension: property 100 sets the interface language (0 follows 4D's Get database localization, 1 English, 2 Japanese, 3 French, 4 German, 5 Spanish; error 52 otherwise); area -1 sets it for the areas created afterwards.",
    "CT GET TIPS ATTRIBUTES": "Stored; tips are shown in the interactive area as a hover label.",
    "CT SET TIPS ATTRIBUTES": "Stored; tips are shown in the interactive area as a hover label.",
    "CT EXPERT COMMAND": "Applies to commands reachable through the area toolbar and CT DO COMMAND.",
    "CT Clipboard to picture": "Reads PNG, TIFF or PDF from the system clipboard and returns PNG.",
    "CT PICTURE TO CLIPBOARD": "Writes PNG to the system clipboard.",
    "CT SET DISPLAY": "Menu bar, chart tools and object tools map to the area toolbar. Rulers (item 9) are drawn along the top and left of the document, in inches for English and centimetres for the other interface languages; they are not printed or exported. Edit > Display toggles items 1, 2, 3, 6 and 9 (17001-17005).",
    "CT Get display": "See CT SET DISPLAY.",
    "CT PRINT MERGE": "One page per record of the current selection, references showing that record's values, printed or written like CT PRINT. The current record is kept. table 0 opens the Create Merge Selection panel in an area shown on a form (choose the table; its current selection is printed after OK) and returns at once; error 4 for an offscreen area.",
    "CT PRINT": "Prints the document page (after Page Setup, the whole sheet at 100%, the document at the margins) as vector PDF through the system print system (macOS) or at printer resolution (Windows). When 4D's print destination is a PDF file (SET PRINT OPTION(Destination option; 3; path), macOS) the page is written there. Otherwise it prints to 4D's current printer (SET CURRENT PRINTER), and a file destination (Destination option 2 with a path) writes the output there without a dialog: a PDF on macOS, the printer's output on Windows (a PDF with Microsoft Print to PDF). Without Page Setup the paper takes the document's orientation. Error 20 when cancelled, 59 when no printer is available.",
}

UNSUPPORTED = {
}


def syntax(cmd):
    params = ";".join(TOKENS[p["type"]] for p in cmd["params"])
    ret = RETURNS.get(cmd["returns"] or "", "")
    return f"{cmd['name']}({params})" + (f":{ret}" if ret else "")


def original_syntax(cmd):
    params = ""
    for i, p in enumerate(cmd["params"]):
        sep = "; " if i else ""
        params += f"{{{sep}{p['name']}}}" if p.get("optional") else f"{sep}{p['name']}"
    ret = f" → {cmd['returns']}" if cmd["returns"] else ""
    return f"{cmd['name']} ({params}){ret}"


def render(commands):
    manifest = {
        "name": "4D Chart",
        "id": 28400,
        "commands": [{"theme": "", "syntax": AREA_NAME, "threadSafe": False}]
        + [{"theme": f"4D Chart: {c['theme']}", "syntax": syntax(c), "threadSafe": c["name"] not in NOT_THREAD_SAFE}
           for c in commands],
    }
    manifest_text = json.dumps(manifest, indent=2, ensure_ascii=False) + "\n"

    lines = ["// Generated by tools/gen_plugin_tables.py from Chart/commands.json. Do not edit.",
             "// Selector 1 is the plugin area; commands follow in manifest order.", ""]
    for index, c in enumerate(commands, start=2):
        ident = "CT_" + "".join(ch if ch.isalnum() else "_" for ch in c["name"][3:])
        lines.append(f"CT_COMMAND({index}, {ident}, \"{c['name']}\")")
    table_text = "\n".join(lines) + "\n"

    doc = ["# 4D Chart command compatibility", "",
           "Generated by `tools/gen_plugin_tables.py` from `Chart/commands.json`, the inventory of all",
           f"{len(commands)} commands of the *4D Chart 2004 Language Reference*. Do not edit by hand.", "",
           "Modernization applied to every command: text is Unicode (UTF-16 in 4D, UTF-8 in the engine);",
           "Integer parameters are declared as Longint (`&L`, 32-bit); Real parameters use `&8`; QuickDraw",
           "PICT is replaced by PNG/JPEG/PDF/SVG. The error sentinel -32000 is kept in output parameters.", "",
           "Optional parameters: the plugin manifest cannot mark them optional, so omitting a trailing",
           "parameter (for example the message of `CT Error`, the format of `CT INSERT FIELD`) compiles",
           "with the warning \"Missing parameter in the plug-in procedure call\" and the command receives",
           "0 or an empty string, its default. Assign a bare `CT Error` to a variable, not directly to an",
           "object property, which the compiler rejects.", "",
           "Compatibility: **exact** (same semantics), **adapted** (works, with the documented difference),",
           "**unsupported** (present for API completeness; returns an error).", "",
           "| # | Original syntax | 4D syntax token | Thread-safe | Compatibility | Notes |",
           "|---|---|---|---|---|---|"]
    for index, c in enumerate(commands, start=2):
        if c["name"] in UNSUPPORTED:
            status, note = "unsupported", UNSUPPORTED[c["name"]]
        elif c["name"] in ADAPTED:
            status, note = "adapted", ADAPTED[c["name"]]
        else:
            status, note = "exact", ""
        if c.get("inferredSignature") and "inferred" not in note:
            note = ("Signature inferred. " + note).strip()
        if c.get("source"):
            # The 2004 PDF lacks this page; the 4D v11 documentation has it.
            note = (note + f" Reference page: [4D v11 documentation]({c['source']}).").strip()
        ts = "no" if c["name"] in NOT_THREAD_SAFE else "yes"
        doc.append(f"| {index} | `{original_syntax(c)}` | `{syntax(c)}` | {ts} | {status} | {note} |")
    doc_text = "\n".join(doc) + "\n"
    return {MANIFEST: manifest_text, TABLE: table_text, DOC: doc_text}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    commands = json.loads(INVENTORY.read_text(encoding="utf-8"))
    names = [c["name"] for c in commands]
    if len(names) != len(set(names)):
        sys.exit("Duplicate command names in inventory")
    for c in commands:
        for p in c["params"]:
            if p["type"] not in TOKENS:
                sys.exit(f"Unknown parameter type {p['type']} in {c['name']}")
    outputs = render(commands)
    stale = []
    for path, text in outputs.items():
        current = path.read_text(encoding="utf-8") if path.exists() else None
        if current != text:
            stale.append(path)
            if not args.check:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(text.encode("utf-8"))
    if args.check and stale:
        sys.exit("Generated files are stale: " + ", ".join(str(p.relative_to(ROOT)) for p in stale))
    print("Tables verified." if args.check else f"Generated {len(outputs)} files for {len(commands)} commands.")


if __name__ == "__main__":
    main()
