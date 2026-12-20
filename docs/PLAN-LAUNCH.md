# Launch plan: component, tutorial, documentation, site and brochure

These start **when all features are ready**: the UI parity phases in
[PLAN-UI-PARITY.md](PLAN-UI-PARITY.md) and the chart types in
[PLAN-CHART-TYPES.md](PLAN-CHART-TYPES.md). Writing about a moving target means rewriting it,
so each item below begins only once the commands, menus and panels it describes are frozen.
Each item is its own PR.

Publishing is separate from building: the site going live, the first public release and any
announcement each need an explicit go-ahead, as the release does today.

## 1. A class-based component layer

**Goal:** new code works with objects, not with area numbers, object IDs and parallel arrays,
while the plugin's 115 commands stay the stable, documented base underneath.

**Shape (to confirm in review):**

| Class | Wraps |
|---|---|
| `cs.Chart.Area` | an area reference (form or offscreen): documents, selection, export, print, properties, events |
| `cs.Chart.Chart` | a chart object: type, options (including the extension block), axes, legend, titles |
| `cs.Chart.Series` / `cs.Chart.Category` | names, values, styles; built from collections or ORDA entity selections |
| `cs.Chart.Shape` / `cs.Chart.Text` / `cs.Chart.Picture` | drawn objects, with position and style |
| `cs.Chart.Style` | fill, line and text attributes as plain objects |
| `cs.Chart.Export` | PNG, JPEG, PDF and SVG to a `4D.File`, a blob or a picture |

**Design rules:**
- Fluent where it reads well (`$chart.type("column").series($sales).legend(True)`), plain properties
  where a value is simply read and written.
- Collections and ORDA in, not arrays: `cs.Chart.Chart.new($area; $entitySelection; "month"; "total")`.
  The class converts to the arrays the commands take.
- Errors as results: each call sets `.errors` (a collection) instead of leaving the caller to read
  `CT Error`; an option throws instead.
- Thread-safe classes for offscreen work (`shared` singletons only where needed), so preemptive
  processes can render charts, as the commands already allow.
- Named constants for chart types, parts and options (no magic numbers), including the extension
  block from [chart-extensions.md](chart-extensions.md).

**Delivery:** a separate component project (`4D Chart Kit` or similar) in this repository, under
`Component/`, distributed as a compiled `.4DZ` beside the plugin in each release. Its tests run
in tool4d in the same CI as the plugin.

**Decided:** the namespace is `cs.Chart`; the component is `ChartKit`
([Component/](../Component/README.md)); it ships compiled (a `.4DZ` built in CI and signed like
the plugin) with its source in the repository; it has the plugin's version number.

**Status:** the classes are written and tested: `Area` (offscreen or form areas; charts from
collections or ORDA; shapes; open, save, export, print), `Chart` (type, named options including
the extension block, legend, titles, values, scale, colours, fonts, 3D view), `Shape`, and the
shared singletons `Type` and `Style`. `test_component` and the ORDA checks in `test_records` run
them from source in tool4d; `test_component_compile` compiles them. Planned `Series`,
`Category` and `Export` classes became collections in `Area.chart()` and `Area` functions.
**Packaging:** the pipeline's optional `components` field (see
[plugin-pipeline.md](plugin-pipeline.md)) compiles `Component/ChartKit` in the macOS test job
and ships `ChartKit.4dbase` beside `Chart.bundle` in the release ZIP and DMG, its Apple silicon
library signed and notarized with the plugin. Checked locally: a compiled host loads the
compiled component and the plugin in compiled mode. Not yet checked: the Intel code path
(Intel Mac or Windows) and a real signed release.

## 2. A sample tutorial project

A 4D project, `Samples/ChartTutorial`, that a new user opens and learns from in about an hour:

- **Lessons as forms**, each with a short explanation, a live chart and "show the code":
  1. a column chart from a collection;
  2. a chart from an ORDA query, refreshed when the data changes;
  3. styling: palettes, gradients, fonts, labels;
  4. combination charts and a second values axis;
  5. the interactive area: toolbars, panels, undo, full window and button mode;
  6. export to PNG, PDF and SVG, and printing a form with a chart;
  7. dashboards: several offscreen charts rendered in a preemptive process;
  8. templates and the extension options.
- Each lesson shown twice: with the component classes, and with the plain commands.
- A small bundled data set (sales by region and month) created by code at first launch, so the
  project ships without a data file.
- Tested in CI: every lesson's code runs in tool4d and its export is compared with a reference
  image (with a tolerance).

## 3. Migration guide for legacy 4D Chart users

For people who have 4D Chart code from 4D 2004 to v18:

- **What stays the same:** every command with its name and parameters; the compatibility matrix.
- **What changed, and what to do:** each item from [compatibility.md](compatibility.md) marked
  "adapted", with before and after.
- **Legacy documents and templates:** from [legacy-formats.md](legacy-formats.md), with worked
  examples.
- **Behaviour differences people will notice:** rendering (anti-aliased, Unicode text, new
  fonts), dialogs that are panels in the area, Windows printing (`Legacy printing layer`).
- **New things worth adopting:** the extension options, export formats, preemptive rendering, the
  component layer.
- **A checklist** for a project upgrade, and a short FAQ.

## 4. A comprehensive manual for new users

Written for someone who has never used 4D Chart:

- **Getting started:** install, first chart on a form, first offscreen chart.
- **Concepts:** areas, documents, objects, charts, series and categories, parts, scope, units.
- **The interactive area:** every menu, toolbar and panel, with screenshots in each interface
  language.
- **Charts:** each chart type with when to use it, its options (legacy and extension), and an
  example image.
- **Command reference:** all 115 commands, generated from `Chart/commands.json` like the
  compatibility tables, so it cannot drift from the code; each with parameters, errors, an
  example, thread safety and notes.
- **Component reference:** generated from the class definitions.
- **Recipes:** dashboards, printing, exporting for the web, client/server templates.
- **Languages:** English first; Japanese next, as the README is already bilingual; other languages
  as resources allow.

Source in Markdown in `docs/manual/`, built into the site (below) and into a PDF.

**Status:** written in `docs/manual/` (English): getting started, concepts, the editor, chart
types, data, export and printing, ChartKit, troubleshooting, and the command reference generated
by `tools/gen_manual.py` (`--check` keeps it current; it also checks samples and images). Every
code sample is a method of the test project run by `test_manual` in `test_all`. Chart and editor
pictures are plugin output (`tools/render_manual_images.py`, `Chart/tests/manual_screens.cpp`);
generated illustrations are listed in `docs/manual/images/manifest.json`. Not yet done: screenshots
in every interface language (only English and one Japanese view), the Japanese translation, the PDF.

## 5. Feature site (GitHub Pages)

- **Content:** a landing page (what it is, a gallery of charts, why move from the legacy plugin),
  downloads (latest release, component, tutorial, brochure), the manual, the migration guide,
  the command reference and release notes.
- **Build:** a static site generator from the same Markdown (MkDocs Material or Astro Starlight,
  to decide), built by a GitHub Actions workflow and deployed to GitHub Pages. The chart gallery
  images are rendered by the plugin itself in CI, so they always match the current release.
- **Design:** a clean product look with 4D's colours, dark mode, search, versioned docs (one
  version per release), English and Japanese.
- **Quality bar:** accessible (WCAG AA), fast (static, optimised images), checked links, and the
  site build fails on a broken link or a missing image.
- **Pipeline rule:** the site workflow is a declared consumer workflow (like
  `canonical-checks.yml`); it never builds, signs or publishes the plugin.

## 6. Product brochure (PDF)

- **Two to four pages:** headline and value; chart gallery; key features (types, interactivity,
  export, languages, cross-platform, signed and notarized); compatibility with legacy code;
  requirements; where to download and learn.
- **Made from source, not by hand:** HTML and CSS with print styles, rendered to PDF in CI (for
  example with a headless browser), using the same gallery images as the site. A new release
  regenerates it.
- English first, Japanese second.

## 7. Brochure download from the site

The brochure PDF is built by the site workflow and published with the site, linked from the
landing and download pages, and attached to each GitHub release.

## Order

| Step | Depends on | Size |
|---|---|---|
| Component layer | features frozen | L |
| Manual (reference generated, guides written) | features frozen; component for its chapter | L |
| Tutorial project | component | M |
| Migration guide | manual structure | M |
| Site | manual, migration guide | M |
| Brochure and its download | site design, gallery | S |

## Still to decide

- Whether the component and tutorial carry their own version numbers or follow the plugin's.
- The site generator, and whether the site lives on `gh-pages` or in a separate repository.
- Who reviews the Japanese text (and any other language) before publication.
- Licences for the tutorial's sample data and any fonts or images used on the site and brochure.
