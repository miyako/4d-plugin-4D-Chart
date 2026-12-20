#!/usr/bin/env python3
"""Generate the generated parts of the user manual (docs/manual) and check the rest.

- The command reference (docs/manual/reference/*.md): one page per theme, built from
  Chart/commands.json (names, parameters, themes), tools/gen_plugin_tables.py (4D syntax, thread
  safety, documented differences), docs/manual/reference/command-notes.json (descriptions, kept
  by hand) and the error messages in Chart/src/core/Api.cpp.
- The code samples: a block between <!-- BEGIN sample NAME --> and <!-- END sample --> in a
  chapter is replaced by the lines between "// manual:begin" and "// manual:end" of the test
  project method Chart/Chart-test/Project/Sources/Methods/NAME.4dm, without the lines that end in
  "manual:hide". test_manual runs those methods in tool4d, so every sample in the manual is tested.

Only text between BEGIN and END markers is generated; prose around it is kept. Run with --check
to verify that everything is current, that every sample method is shown in the manual, that every
command has notes, and that every image the manual shows exists (and AI images are in the
manifest)."""

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gen_plugin_tables as tables  # noqa: E402

MANUAL = ROOT / "docs" / "manual"
REFERENCE = MANUAL / "reference"
NOTES = REFERENCE / "command-notes.json"
INVENTORY = ROOT / "Chart" / "commands.json"
METHODS = ROOT / "Chart" / "Chart-test" / "Project" / "Sources" / "Methods"
API = ROOT / "Chart" / "src" / "core" / "Api.cpp"
DOCUMENT_H = ROOT / "Chart" / "src" / "core" / "Document.h"
MANIFEST = MANUAL / "images" / "manifest.json"
AI_FOLDERS = ("art", "diagrams")
DRIVERS = {"manual_records", "manual_images"}  # run the samples; not samples themselves

THEMES = [  # page, theme in commands.json, title, introduction
    ("area-control", "Area Control", "Area control",
     "Commands that control how an area behaves: running menu commands, reading menu status, "
     "events, errors, expert mode, what the area displays, document size and area properties."),
    ("objects", "Objects", "Objects",
     "Commands that draw objects (text, lines, rectangles, ovals, polygons, pictures), find them, "
     "select, move, size and align them, and read or set their text, line and fill attributes."),
    ("area", "Area", "Area",
     "Commands that work on a whole area: offscreen areas, documents, pictures, fields and copying "
     "between areas."),
    ("chart", "Chart", "Charts",
     "Commands that create charts and set their type, options, axes, scales, labels, titles, "
     "legends, value labels, colours and 3D view."),
    ("printing", "Printing", "Printing",
     "Commands that print a document, or one page per record with field references filled in."),
    ("utilities", "Utilities", "Utilities",
     "Colours, palette indexes, fonts and the clipboard."),
]

BEGIN = re.compile(r"<!-- BEGIN (?P<kind>[a-z]+)(?: (?P<arg>[^ ]+))? -->\n(?P<body>.*?)<!-- END (?P=kind) -->",
                   re.S)


def anchor(name):
    return re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")


def md(text):
    """Escapes table cell text."""
    return str(text).replace("|", "\\|").replace("\n", " ")


# ---------------------------------------------------------------------------------------------
# Samples

def sample_code(name):
    path = METHODS / f"{name}.4dm"
    if not path.exists():
        raise SystemExit(f"Sample method not found: {path.relative_to(ROOT)}")
    lines = path.read_text(encoding="utf-8").splitlines()
    try:
        start = lines.index("// manual:begin")
        end = lines.index("// manual:end")
    except ValueError:
        raise SystemExit(f"{path.name}: missing // manual:begin or // manual:end")
    shown = [l for l in lines[start + 1:end] if not l.rstrip().endswith("manual:hide")]
    # 4D's editor writes tabs and a trailing space after some keywords ("End if "): keep the
    # tabs, drop trailing blanks.
    return "\n".join(l.rstrip() for l in shown)


def sample_methods():
    return sorted(p.stem for p in METHODS.glob("manual_*.4dm") if p.stem not in DRIVERS)


def render_sample(name):
    return f'<a id="sample-{anchor(name[len("manual_"):])}"></a>\n\n```4d\n{sample_code(name)}\n```\n'


# ---------------------------------------------------------------------------------------------
# Reference

def error_messages():
    text = API.read_text(encoding="utf-8")
    messages = {int(c): m for c, m in re.findall(r'\{(\d+), "([^"]*)"\}', text)}
    used = {int(c) for c in re.findall(r"kErr\w+ = (\d+)", DOCUMENT_H.read_text(encoding="utf-8"))}
    used.add(59)  # printing: no printer (a bare number in the print code)
    return {c: messages.get(c, "") for c in sorted(used)}


def samples_by_command(commands, chapters):
    """Command name -> [(chapter file, sample name)] for the samples that call it."""
    where = {}
    shown = {}
    for chapter in chapters:
        for m in BEGIN.finditer(chapter.read_text(encoding="utf-8")):
            if m["kind"] == "sample":
                shown.setdefault(m["arg"], chapter.name)
    names = sorted((c["name"] for c in commands), key=len, reverse=True)
    pattern = re.compile("|".join(re.escape(n) for n in names))
    for sample, chapter in sorted(shown.items(), key=lambda s: (s[1], s[0])):
        code = sample_code(sample)
        for found in sorted(set(pattern.findall(code))):
            where.setdefault(found, []).append((chapter, sample))
    return where


def type_label(p):
    return p["type"] + (" (output)" if p["dir"] == "out" else "")


def render_command(c, notes, errors, used):
    n = notes[c["name"]]
    out = [f"### {c['name']}", "", f"`{tables.original_syntax(c)}`", "", n["summary"], ""]
    if c["params"]:
        out += ["| Parameter | Type | Description |", "|---|---|---|"]
        for p in c["params"]:
            optional = " (optional)" if p.get("optional") else ""
            out.append(f"| `{p['name']}`{optional} | {type_label(p)} | {md(n['params'].get(p['name'], ''))} |")
        out.append("")
    if c["returns"]:
        out += [f"**Returns** ({c['returns']}): {n['returns'] or ''}".rstrip(), ""]
    if n["notes"]:
        out += [f"- {note}" for note in n["notes"]] + [""]
    if c["name"] in tables.ADAPTED:
        out += [f"**Difference from the legacy plugin:** {tables.ADAPTED[c['name']]}", ""]
    if n["errors"]:
        items = []
        for e in sorted(n["errors"], key=lambda e: e["code"]):
            items.append(f"[{e['code']}](errors.md#error-{e['code']}) {e['when']}")
        out += ["**Errors:** " + "; ".join(items) + ".", ""]
    safe = "no, run it in a cooperative process" if c["name"] in tables.NOT_THREAD_SAFE else "yes"
    out += [f"**Thread-safe:** {safe}. **4D syntax:** `{tables.syntax(c)}`", ""]
    if c["name"] in used:
        links = ", ".join(f"[{s[len('manual_'):].replace('_', ' ')}](../{ch}#sample-{anchor(s[len('manual_'):])})"
                          for ch, s in used[c["name"]])
        out += [f"**In the manual's samples:** {links}", ""]
    return "\n".join(out)


def default_page(title, intro):
    return (f"# {title}\n\n{intro}\n\n"
            "<!-- BEGIN reference -->\n<!-- END reference -->\n")


def render_reference(commands, notes, errors, used):
    pages = {}
    for page, theme, title, intro in THEMES:
        members = [c for c in commands if c["theme"] == theme]
        toc = ["| Command | Summary |", "|---|---|"]
        toc += [f"| [{c['name']}](#{anchor(c['name'])}) | {md(notes[c['name']]['summary'])} |" for c in members]
        body = "\n".join(toc) + "\n\n" + "\n".join(render_command(c, notes, errors, used) for c in members)
        pages[REFERENCE / f"{page}.md"] = ("reference", None, body, default_page(title, intro))
    index = ["| Theme | Commands |", "|---|---|"]
    for page, theme, title, _ in THEMES:
        members = [c for c in commands if c["theme"] == theme]
        names = ", ".join(f"[{c['name']}]({page}.md#{anchor(c['name'])})" for c in members)
        index.append(f"| [{title}]({page}.md) ({len(members)}) | {names} |")
    pages[REFERENCE / "README.md"] = ("index", None, "\n".join(index) + "\n",
                                      "# Command reference\n\n<!-- BEGIN index -->\n<!-- END index -->\n")
    rows = ["| Code | Message |", "|---|---|"]
    rows += [f'| <a id="error-{c}"></a>{c} | {md(m)} |' for c, m in errors.items()]
    pages[REFERENCE / "errors.md"] = ("errors", None, "\n".join(rows) + "\n",
                                      "# Error codes\n\n<!-- BEGIN errors -->\n<!-- END errors -->\n")
    return pages


# ---------------------------------------------------------------------------------------------

def fill(text, generated, path):
    """Replaces the body of each BEGIN/END block in text; generated: (kind, arg) -> body."""
    seen = set()

    def repl(m):
        key = (m["kind"], m["arg"])
        if key not in generated:
            raise SystemExit(f"{path.relative_to(ROOT)}: unknown block <!-- BEGIN {m['kind']} {m['arg'] or ''} -->")
        seen.add(key)
        return f"<!-- BEGIN {m['kind']}{' ' + m['arg'] if m['arg'] else ''} -->\n{generated[key]}<!-- END {m['kind']} -->"

    out = BEGIN.sub(repl, text)
    return out, seen


def check_notes(commands, notes):
    problems = []
    names = {c["name"] for c in commands}
    for extra in sorted(set(notes) - names):
        problems.append(f"command-notes.json: unknown command {extra}")
    for c in commands:
        n = notes.get(c["name"])
        if n is None:
            problems.append(f"command-notes.json: no entry for {c['name']}")
            continue
        if not n.get("summary"):
            problems.append(f"command-notes.json: {c['name']} has no summary")
        want = [p["name"] for p in c["params"]]
        if sorted(n.get("params", {})) != sorted(want):
            problems.append(f"command-notes.json: {c['name']} parameters {sorted(n.get('params', {}))} != {sorted(want)}")
        for e in n.get("errors", []):
            if not isinstance(e.get("code"), int):
                problems.append(f"command-notes.json: {c['name']} has an error without a code")
    return problems


def check_images(chapters):
    problems = []
    image_ref = re.compile(r"!\[[^\]]*\]\(([^)\s]+)")
    for page in chapters:
        for target in image_ref.findall(page.read_text(encoding="utf-8")):
            if not (page.parent / target).resolve().exists():
                problems.append(f"{page.relative_to(ROOT)}: missing image {target}")
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8")) if MANIFEST.exists() else {"images": []}
    listed = {e["file"] for e in manifest["images"]}
    for e in manifest["images"]:
        for key in ("file", "model", "prompt"):
            if not e.get(key):
                problems.append(f"images/manifest.json: an entry has no {key}")
        if e.get("file") and not (MANIFEST.parent / e["file"]).exists():
            problems.append(f"images/manifest.json: {e['file']} does not exist")
    for folder in AI_FOLDERS:
        for f in sorted((MANIFEST.parent / folder).glob("*")):
            rel = f"{folder}/{f.name}"
            if f.is_file() and rel not in listed:
                problems.append(f"images/{rel}: AI image not recorded in images/manifest.json")
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true", help="fail if anything generated is stale")
    args = parser.parse_args()

    commands = json.loads(INVENTORY.read_text(encoding="utf-8"))
    notes = json.loads(NOTES.read_text(encoding="utf-8"))
    problems = check_notes(commands, notes)
    if problems:
        sys.exit("\n".join(problems))

    chapters = sorted(p for p in MANUAL.glob("*.md"))
    errors = error_messages()
    used = samples_by_command(commands, chapters)
    outputs = {}
    shown = set()

    # Chapters: samples.
    for chapter in chapters:
        text = chapter.read_text(encoding="utf-8")
        generated = {("sample", m["arg"]): render_sample(m["arg"]) for m in BEGIN.finditer(text) if m["kind"] == "sample"}
        new, seen = fill(text, generated, chapter)
        shown |= {arg for _, arg in seen}
        outputs[chapter] = new

    # Reference pages.
    for path, (kind, arg, body, default) in render_reference(commands, notes, errors, used).items():
        text = path.read_text(encoding="utf-8") if path.exists() else default
        new, seen = fill(text, {(kind, arg): body}, path)
        if (kind, arg) not in seen:
            problems.append(f"{path.relative_to(ROOT)}: no <!-- BEGIN {kind} --> block")
        outputs[path] = new

    for missing in sorted(set(sample_methods()) - shown):
        problems.append(f"Sample {missing}.4dm is not shown in any chapter")
    problems += check_images(chapters + sorted(REFERENCE.glob("*.md")))

    stale = []
    for path, text in outputs.items():
        current = path.read_text(encoding="utf-8") if path.exists() else None
        if current != text:
            stale.append(path)
            if not args.check:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(text.encode("utf-8"))
    if args.check and stale:
        problems.append("Generated parts are stale (run tools/gen_manual.py): "
                        + ", ".join(str(p.relative_to(ROOT)) for p in stale))
    if problems:
        sys.exit("\n".join(problems))
    print("Manual verified." if args.check else f"Updated {len(stale)} of {len(outputs)} manual pages.")


if __name__ == "__main__":
    main()
