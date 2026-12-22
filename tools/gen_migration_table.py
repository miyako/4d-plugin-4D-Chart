#!/usr/bin/env python3
"""Generate docs/migration/commands.md, the command table of the migration guide, from
Chart/commands.json and the compatibility notes of tools/gen_plugin_tables.py (the same
sources as docs/compatibility.md). Run with --check to verify that the file is current."""

import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gen_plugin_tables as tables  # noqa: E402

ROOT = tables.ROOT
OUT = ROOT / "docs" / "migration" / "commands.md"

STATUS = {"exact": "Same", "adapted": "Changed", "unsupported": "Not supported"}

# What to do in migrated code, for each command that is not "exact". Keep in step with the
# ADAPTED notes of gen_plugin_tables.py; main() fails when one is missing.
ACTIONS = {
    "CT Chart arrays": "Nothing for types 1-8 and 100-105. Optional: types 9-14 (bubble, waterfall, stock, histogram, box plot, heat map).",
    "CT Get chart type": "If code branches on the type, allow for 9-14.",
    "CT SET 3D VIEW": "Nothing. Optional: rotations up to 360 degrees.",
    "CT SET CHART TYPE": "Nothing for legacy types. Check CT Error when switching to types 9-14: unfitting data is refused.",
    "CT UPDATE CHART": "Nothing for legacy types.",
    "CT RGB to color": "Nothing if you pass 16-bit components (0-65535), as legacy code did. Don't build colour longints by hand from the old layout: call this command, or use the value 0x00RRGGBB directly.",
    "CT COLOR TO RGB": "Nothing. Components come back in 0-65535, as before.",
    "CT Index to color": "Nothing. Indexed colours keep their meaning.",
    "CT Color to index": "Nothing.",
    "CT Font name": "Don't store font numbers: they are not the old Mac or Windows font IDs. Store names and convert with CT Font number when you need a number.",
    "CT Font number": "Replace hard-coded font numbers with CT Font number(\"name\"). A font missing on the machine draws in the default face.",
    "CT Area to picture": "Code that expected PICT gets PNG. The picture can be stored and turned back into a chart with CT PICTURE TO AREA.",
    "CT PICTURE TO AREA": "Nothing for pictures made by this plugin. Other pictures, legacy charts included, replace the area's objects as a plain picture.",
    "CT Get chart picture": "Nothing.",
    "CT SAVE DOCUMENT": "Documents are JSON (.4dct). Add an export type (\"PNG\", \"JPEG\", \"PDF\", \"SVG\") where you used to export PICT.",
    "CT OPEN DOCUMENT": "Legacy binary documents give error 17: rebuild them (see Legacy documents and templates).",
    "CT AREA TO FIELD": "Use a Picture field (another field type gives error 54). Fields written by the legacy plugin can't be read back as charts.",
    "CT FIELD TO AREA": "A legacy picture comes back as a plain picture, not a chart: rebuild those charts and store them again.",
    "CT INSERT FIELD": "Nothing. Use CT DO COMMAND(area; 6006) to show values instead of references.",
    "CT INSERT EXPRESSION": "Nothing; the expression is a project method name.",
    "CT SET TEXT ATTRIBUTES": "Nothing. Scope -3 now styles only the highlighted characters.",
    "CT GET TEXT ATTRIBUTES": "Nothing.",
    "CT DO COMMAND": "Dialog codes return while the dialog is still open: don't read its result on the next line. File codes use 4D's Select document; Save as Template writes the new format.",
    "CT MENU STATUS": "If you compare menu names, set the language with CT SET AREA PROPERTY(area; 100; …) first. Codes 12009-12014 are the new chart types.",
    "CT SET ENTERABLE": "Nothing. Pass buttonMode 1 if a small area must show its document instead of a button.",
    "CT SET REFNUM": "Check CT Error after it: an unknown object ID is now error 12.",
    "CT SET LABEL ATTRIBUTES": "Nothing.",
    "CT SET CHART OPTIONS": "Nothing for legacy arrays. Optional: elements 21-40 (extension block, 3D options 33-39 included).",
    "CT GET CHART OPTIONS": "Size arrays from the result, not from a constant: it can return 40 elements.",
    "CT SET CHART FILL ATTRIBUTES": "Nothing. Optional: gradient patterns 100-103.",
    "CT SET CHART LINE ATTRIBUTES": "Nothing. Optional: part types 10 to 13.",
    "CT SET AXIS ATTRIBUTES": "Nothing. Optional: axis 3.",
    "CT GET AXIS ATTRIBUTES": "Nothing.",
    "CT SET TITLE ATTRIBUTES": "Nothing. Optional: axis 3.",
    "CT GET TITLE ATTRIBUTES": "Nothing.",
    "CT SHOW GRID LINES": "Nothing. Optional: axis 3.",
    "CT GET PROPERTIES": "Nothing.",
    "CT SET PROPERTIES": "Save documents in code before a form closes: closing a form shows no save alert. hotlinkType is stored and has no effect.",
    "CT GET AREA PROPERTY": "Nothing.",
    "CT SET AREA PROPERTY": "Nothing. Optional: property 100 (interface language).",
    "CT GET TIPS ATTRIBUTES": "Nothing.",
    "CT SET TIPS ATTRIBUTES": "Nothing.",
    "CT EXPERT COMMAND": "Nothing.",
    "CT Clipboard to picture": "Nothing. The picture is PNG.",
    "CT PICTURE TO CLIPBOARD": "Nothing.",
    "CT SET DISPLAY": "Nothing.",
    "CT Get display": "Nothing.",
    "CT PRINT MERGE": "As CT PRINT.",
    "CT PRINT": "Choose the printer with SET CURRENT PRINTER; for a file, use SET PRINT OPTION(Destination option; …). On Windows, form printing needs SET PRINT OPTION(Legacy printing layer option; 1).",
}

# The cs.Chart member that does the same job, where there is one.
CHARTKIT = {
    "CT Error": "`.errors`, `.ok`",
    "CT SET DISPLAY": "`Area.display()`",
    "CT SET DOCUMENT SIZE": "`Area.size()`",
    "CT SET AREA PROPERTY": "`Area.language()` (property 100)",
    "CT Draw text": "`Area.text()`",
    "CT Draw line": "`Area.line()`",
    "CT Draw rectangle": "`Area.rectangle()`",
    "CT Draw oval": "`Area.oval()`",
    "CT GET BOUNDARY": "`Shape.bounds`",
    "CT SET TEXT ATTRIBUTES": "`Shape.font()`",
    "CT SET LINE ATTRIBUTES": "`Shape.line()`",
    "CT SET FILL ATTRIBUTES": "`Shape.fill()`",
    "CT MOVE": "`Shape.frame()`, `Chart.frame()`",
    "CT SIZE": "`Shape.frame()`, `Chart.frame()`",
    "CT Count": "`Area.count()`",
    "CT Area to picture": "`Area.picture()`",
    "CT OPEN DOCUMENT": "`Area.open()`",
    "CT SAVE DOCUMENT": "`Area.save()`, `Area.toBlob()`",
    "CT New offscreen area": "`cs.Chart.Area.new()`",
    "CT DELETE OFFSCREEN AREA": "`Area.close()`",
    "CT Chart arrays": "`Area.chart()`",
    "CT Chart selection": "`Area.chartFromEntities()` (ORDA)",
    "CT Chart data": "`Area.chartFromEntities()` with a series attribute",
    "CT SET CHART FILL ATTRIBUTES": "`Chart.color()` (series)",
    "CT SET CHART LINE ATTRIBUTES": "`Chart.color()` (series)",
    "CT SET CHART TEXT ATTRIBUTES": "`Chart.font()`",
    "CT SET VALUE ATTRIBUTES": "`Chart.values()`",
    "CT SET TITLE ATTRIBUTES": "`Chart.title()`",
    "CT SET LEGEND ATTRIBUTES": "`Chart.legend()`",
    "CT SET REAL SCALE": "`Chart.scale()`",
    "CT SET 3D VIEW": "`Chart.view()`",
    "CT SET CHART OPTIONS": "`Chart.options()`",
    "CT Get chart type": "`Chart.kind`",
    "CT SET CHART TYPE": "`Chart.type()`",
    "CT UPDATE CHART": "`Chart.update()`",
    "CT PRINT": "`Area.print()`",
    "CT RGB to color": "`cs.Chart.Style.me.color()`",
    "CT Index to color": "`cs.Chart.Style.me.color({index})`",
    "CT Font number": "`cs.Chart.Style.me.font()`",
}


def cell(text):
    return text.replace("|", "\\|").replace("<", "&lt;").replace(">", "&gt;")


def render(commands):
    counts = {"exact": 0, "adapted": 0, "unsupported": 0}
    themes = []
    for c in commands:
        if c["theme"] not in themes:
            themes.append(c["theme"])
    doc = ["# Command compatibility for migration", "",
           "Generated by `tools/gen_migration_table.py` from `Chart/commands.json` and the notes of",
           "`tools/gen_plugin_tables.py`, the sources of the [compatibility matrix](../compatibility.md).",
           "Do not edit by hand.", "",
           "- **Same**: same name, parameters and behaviour; legacy code needs no change.",
           "- **Changed**: same name and parameters; the behaviour differs as described. Most changes",
           "  are additions that old code never meets.",
           "- **Not supported**: present so that code compiles, but returns an error.", "",
           "Every command also takes Unicode text and 32-bit integers, and the plugin's pictures are",
           "PNG, not PICT. *Preemptive* tells whether the command can run in a preemptive process.",
           "*ChartKit* names the `cs.Chart` member that does the same job.", ""]
    body = []
    for theme in themes:
        body += [f"## {theme}", "",
                 "| Command | Status | What changed | What to do | Preemptive | ChartKit |",
                 "|---|---|---|---|---|---|"]
        for c in commands:
            if c["theme"] != theme:
                continue
            name = c["name"]
            if name in tables.UNSUPPORTED:
                status, note = "unsupported", tables.UNSUPPORTED[name]
            elif name in tables.ADAPTED:
                status, note = "adapted", tables.ADAPTED[name]
            else:
                status, note = "exact", ""
            counts[status] += 1
            action = ACTIONS.get(name, "") if status != "exact" else ""
            ts = "no" if name in tables.NOT_THREAD_SAFE else "yes"
            body.append(f"| `{tables.original_syntax(c)}` | {STATUS[status]} | {cell(note)} | "
                        f"{cell(action)} | {ts} | {CHARTKIT.get(name, '')} |")
        body.append("")
    doc += [f"**{len(commands)} commands:** {counts['exact']} same, {counts['adapted']} changed, "
            f"{counts['unsupported']} not supported.", ""]
    return "\n".join(doc + body).rstrip() + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    commands = json.loads(tables.INVENTORY.read_text(encoding="utf-8"))
    names = {c["name"] for c in commands}
    missing = sorted((set(tables.ADAPTED) | set(tables.UNSUPPORTED)) - set(ACTIONS))
    if missing:
        sys.exit("No migration action for: " + ", ".join(missing))
    unknown = sorted((set(ACTIONS) | set(CHARTKIT)) - names)
    if unknown:
        sys.exit("Not in the inventory: " + ", ".join(unknown))
    text = render(commands)
    if args.check:
        if not OUT.exists() or OUT.read_text(encoding="utf-8") != text:
            sys.exit(f"{OUT.relative_to(ROOT)} is out of date: run python3 tools/gen_migration_table.py")
        return
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
