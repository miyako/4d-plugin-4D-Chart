# Product brochure

`4D-Chart-brochure.pdf`: seven A4 pages about 4D Chart 0.1.0, for download from the feature
site. It is built from source, not by hand:

| Path | What |
|---|---|
| `index.html`, `brochure.css` | The pages, with print styles (A4, no margins). |
| `images/product/` | Every picture of the product: charts and frames of the editor. |
| `shots/` | The program that renders `images/product/` (see below). |
| `images/art/` | Illustrations generated with OpenRouter's Image API; `manifest.json` lists each one's model, prompt, settings and cost. |
| `build.py` | Builds the PDF. |

```bash
python3 docs/brochure/build.py
```

prints `index.html` to the PDF with headless Chrome or Chromium (`--chrome` or `$CHROME` if it is
not found). `--preview` also writes page images to `.build/preview` (needs `pdftoppm`).

```bash
python3 docs/brochure/build.py --shots --skia-archives Chart/build/_deps/skia-archives
```

first re-renders the product images: it builds `shots/` in `.build/shots` against the plugin's
own chart core, Skia renderer and Dear ImGui editor (the libraries the plugin links), and runs it.
The charts are exported as the plugin exports them; the editor frames are what a form's chart
area draws, rendered headless. It needs the submodules and CMake; `--skia-archives` reuses
already downloaded skia-pack archives. Run it when the renderer or the editor changes.

Rules for the content:

- Every claim must hold for the release the brochure names; the sources are the README,
  `docs/compatibility.md`, `docs/chart-extensions.md`, `Component/` and the release itself.
- Pictures of the product come only from `shots/`. Generated illustrations show no product
  interface, text or logos, and say so on the last page.
- The charts use sample data, and say so.
