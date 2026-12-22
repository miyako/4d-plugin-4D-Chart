# Images of the migration guide

Every chart and editor view is output of the plugin itself. One decorative header was made with
an image model; it shows no chart, data, text or interface.

| File | Source | How it is made |
|---|---|---|
| `01-arrays.png` | Plugin (tool4d) | `test_migration` sample 1, written by `migration_images`. The legacy-code version of the chart exports the same PNG, byte for byte (checked by the test). |
| `02-styled.png` | Plugin (tool4d) | `test_migration` sample 2, as above. |
| `03-options.png` | Plugin (tool4d) | `test_migration` sample 3. |
| `04-extensions-line.png` | Plugin (tool4d) | `migration_images`: smooth lines, circle markers, linear trend, colour-blind palette. |
| `05-extensions-donut.png` | Plugin (tool4d) | `migration_images`: pie with a 50 % hole, pastel palette. |
| `06-extensions-combination.png` | Plugin (tool4d) | `migration_images`: series 2 as a line over rounded columns. |
| `07-extensions-waterfall.png` | Plugin (tool4d) | `migration_images`: chart type 10, without its total bar and legend. |
| `editor.png` | Plugin (4D 21.3, macOS) | `migration_shots`: `FORM SCREENSHOT` of `migration_form`, English interface, rulers on, chart selected. |
| `panel-options.png` | Plugin (4D 21.3, macOS) | `migration_shots`: the same form after `CT DO COMMAND(area; 4010)` (Chart > Options). |
| `header.jpg` | AI image model | See below. |

To regenerate the plugin images, from the repository root:

```bash
"/Applications/4D 21.3 LTS (100719)/tool4d.app/Contents/MacOS/tool4d" --dataless --opening-mode interpreted --startup-method=migration_images "--project=$PWD/Chart/Chart-test/Project/Chart.4DProject"
```

```bash
open -W -n -a "/Applications/4D 21.3 LTS (100719)/4D.app" --args --project "$PWD/Chart/Chart-test/Project/Chart.4DProject" --opening-mode interpreted --dataless --user-param migration_shots
```

## header.jpg

- **Model:** `google/gemini-nano-banana-3` through OpenRouter, aspect ratio 4:1, resolution 2K
  (4096 × 1024 JPEG), then resized to 2048 px wide with `sips` (quality 80).
- **Date:** 2026-12-20.
- **Prompt:**

  > A restrained, minimal editorial header illustration for a software migration guide. On the
  > left, a small worn beige vintage computer-era tile made of coarse pixel blocks and dithered
  > grey stripes; a single clean flowing line travels to the right into a crisp, smooth, softly
  > glowing modern tile with gentle rounded shapes. Flat vector style, generous white space,
  > muted navy, sky blue and warm amber accents on an off-white background. No text, no
  > letters, no numbers, no logos, no charts with axes or data.
