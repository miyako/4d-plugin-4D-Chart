# Chart Tutorial: a 4D project of chart lessons

A 4D project that teaches the 4D Chart plugin and its class component, ChartKit (`cs.Chart`),
by running small pieces of code. Pick a lesson, click a step, and see the chart next to the
code that made it. The chart area is live: use its menus and tools to change what a step made.

| Lesson | Steps |
|---|---|
| 1. A first chart | from collections, from arrays, changing the type |
| 2. Chart types | column, bar, stacked, line, area, pie, polar, 3D column, 3D surface |
| 3. Styling | palettes, titles and legend, fonts, axis scale and colours, combination charts and trends |
| 4. Shapes and text | text objects, drawings, notes on a chart |
| 5. Charts from ORDA | entity selections, queries, several series, two axes, changing data |
| 6. The interactive editor | editor, read-only viewer, interface language, Options panel, full window |
| 7. Save, export, print | `.4dct`, PNG, SVG, PDF, blobs and pictures, printing |
| 8. Print merge | field and expression references, one page per record |
| 9. CT commands and ChartKit | the same chart both ways, mixing them, errors |
| 10. More chart types | bubble, waterfall, stock, histogram, box plot, heat map |

## Opening it

You need 4D 21 LTS and the plugin. The plugin is a build product, so it is not in the
repository: put `Chart.bundle` in a `Plugins` folder beside this file.

```
Samples/ChartTutorial/
  Plugins/Chart.bundle      <- you add this
  Project/ChartTutorial.4DProject
```

ChartKit needs no installation. `Project/Sources/dependencies.json` names it, and
`environment4d.json` points to its source in `../../Component/ChartKit`, so keep this folder
inside a copy of the whole repository.

### With a released plugin

1. Clone or download [the repository](https://github.com/miyako/4d-plugin-4D-Chart).
2. Download the ZIP or DMG of the
   [latest release](https://github.com/miyako/4d-plugin-4D-Chart/releases/latest).
3. Copy its `Chart.bundle` to `Samples/ChartTutorial/Plugins/`.
4. Open `Project/ChartTutorial.4DProject` in 4D (interpreted, the default).

In lesson 10, the histogram, box plot and heat map steps need a version newer than 0.1.1: with
0.1.1 they report "Invalid chart type". The bubble, waterfall and stock steps work with 0.1.1.
[v0.1.0](https://github.com/miyako/4d-plugin-4D-Chart/releases/tag/v0.1.0) is older still: it has
none of these six types, and lacks the 3D options used in lesson 2.

### With a plugin built from source

On macOS, from the repository's root:

```bash
git submodule update --init
```

```bash
cmake -S Chart -B Chart/build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build Chart/build -j 8
```

```bash
mkdir -p Samples/ChartTutorial/Plugins && cp -R Chart/Chart-test/Plugins/Chart.bundle Samples/ChartTutorial/Plugins/
```

## Using it

- The first run creates the sample data: four regions and their sales of three products over
  twelve months (`tutorial_seed`). Lesson 5 can change it and reset it.
- After closing the window, run the method `tutorial_open` to open it again.
- Each step is a project method, `lesson<number>_<name>`, that takes a `cs.Chart.Area` and
  returns the text shown under the chart. Copy one into your own project to start from it.
- Files that lessons write go to `Output`, beside this file.
- The lesson list is `Resources/lessons.json`. To add a step, write its method and list it there.

The window runs in 4D's main process, but your own forms don't have to: the plugin's panels, full
window and `CT PRINT MERGE` work in any cooperative process. In a preemptive process they answer
error 4 ("Item disabled"), as they do in every process but the main one with older builds of the
plugin.

## Checking it

`tutorial_check` runs every step on an offscreen area, except those that need a person,
checks that the project compiles, and prints `PASS` or `FAIL` with the reasons. It also exports
each chart to `Output/check`. It makes the sample data again. From this folder:

```bash
"/Applications/4D 21.3 LTS (100719)/tool4d.app/Contents/MacOS/tool4d" --opening-mode interpreted --startup-method=tutorial_check --create-data "--data=$PWD/Data/data.4DD" "--project=$PWD/Project/ChartTutorial.4DProject"
```

`tutorial_form_check` runs the steps in the window itself, in 4D. It writes `form_check.json`
and a picture of each lesson to the `Logs` folder beside
the data file, then quits:

```bash
open -n -a "/Applications/4D 21.3 LTS (100719)/4D.app" --args --project "$PWD/Project/ChartTutorial.4DProject" --opening-mode interpreted --user-param tutorial_form_check
```
