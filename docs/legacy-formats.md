# Legacy binary documents and templates

**Decision:** this plugin does not read or write the binary document and template formats of the
original 4D Chart. Documents and templates use the versioned JSON format described in
[PLAN.md](PLAN.md) (phase 10).

## Why

- **No specification.** The legacy format was never published. The 2004 Language Reference and
  the 4D v11 pages describe commands, not the file layout.
- **No samples.** No legacy documents or templates were available to reverse-engineer or test
  against (DESIGN §11.2). An importer written blind could misread files silently, which is worse
  than refusing them.
- **Different object model.** Even with a specification, some legacy drawing details (QuickDraw
  patterns, bitmap fonts, PICT pictures) have no exact equivalent in the new renderer. A
  lossy import would still need a person to check every chart.

## What happens instead

| Situation | Result |
|---|---|
| `CT OPEN DOCUMENT` on a legacy binary file | Error 17 (wrong file type); the area is unchanged. |
| `CT FIELD TO AREA` on a Picture field written by the legacy plugin | Not read as a chart: a picture 4D can convert replaces the area's objects as a plain picture. |
| A legacy template `<area name>_` in the database folder | Not loaded (it is not a readable document); the area starts empty, as without a template. |
| `CT SAVE DOCUMENT` with type `""` or `"4DCT"` | Writes the new JSON format, not the legacy one. |

The new format can also travel inside pictures: PNG (`tEXt` chunk) and SVG (`<metadata>`) exports
carry the document, so `CT FIELD TO AREA` and `CT OPEN DOCUMENT` read them back.

## Moving charts from the legacy plugin

Charts built by 4D code move over unchanged: every command keeps its name, parameters and
behaviour ([compatibility.md](compatibility.md)), so the same methods rebuild the same charts.
For charts edited by hand and stored only as legacy documents:

1. In the old 4D version, export each chart as a picture for reference.
2. In the new plugin, rebuild the chart (or write the 4D code that builds it) and compare.
3. Save it with `CT SAVE DOCUMENT` or `CT AREA TO FIELD`, or as a template with File > Save as
   Template (1006).

The [migration guide](migration/README.md#legacy-documents-and-templates) covers this with worked examples.
If legacy samples and a description of the format become available, an import tool outside the
plugin (reading the old file and writing 4D code or the JSON format) remains possible.
