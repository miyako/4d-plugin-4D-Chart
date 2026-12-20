# 4D Chart user manual

4D Chart draws business charts and simple drawings in 4D applications. You can build a chart in
code and save it as a PNG, JPEG, PDF or SVG file, or put a chart area on a form where users can
edit charts with menus, tools and dialog panels. This plugin is a modern replacement for the classic 4D Chart plugin. It
keeps the `CT` command language and draws with Skia, on macOS and Windows.

This manual is for people who have never used 4D Chart. If you are moving code from the legacy
plugin, read the migration guide first (a separate document); the
[compatibility matrix](../compatibility.md) lists every difference command by command.

## Contents

1. [Getting started](01-getting-started.md): install the plugin and the ChartKit component, make
   a first chart in code and on a form.
2. [Concepts](02-concepts.md): areas, documents, objects, charts, scopes, units, offscreen areas and errors.
3. [The interactive editor](03-editor.md): menus, tools, dialog panels, rulers, text styles,
   alerts and the database features.
4. [Charts](04-chart-types.md): the 14 chart types, their options, axes, legends, titles, value
   labels, colours and 3D views.
5. [Working with data](05-data.md): arrays, records, ORDA, field references and print merge.
6. [Export and printing](06-export-printing.md): files, pictures, printing and charts made in
   preemptive processes.
7. [The ChartKit classes](07-chartkit.md): `cs.Chart`, the object-oriented layer over the commands.
8. [Command reference](reference/README.md): every `CT` command, with its parameters, errors
   and thread safety. [Error codes](reference/errors.md).
9. [Troubleshooting](08-troubleshooting.md).

## About this manual

- Every 4D code sample is a method of the plugin's test project and runs in tool4d with the
  test suite (`test_manual`), so the samples match the plugin. `tools/gen_manual.py` copies the
  samples into these pages and generates the command reference from the plugin's command
  inventory; `tools/gen_manual.py --check` fails if a page is out of date.
- Pictures of charts and of the editor are real output of the plugin, made by
  `tools/render_manual_images.py`. The chapter illustrations are generated images; their models
  and prompts are recorded in [images/manifest.json](images/manifest.json).
- Version: 4D Chart 0.1.0. Tested with 4D 21 LTS on macOS and Windows.
