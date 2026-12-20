# Product brochure

Seven A4 pages about 4D Chart 0.1.0, for download from the feature site, in five editions:
`4D-Chart-brochure.pdf` (English) and `4D-Chart-brochure.ja.pdf`, `.fr.pdf`, `.de.pdf`,
`.es.pdf`. They are built from source, not by hand:

| Path | What |
|---|---|
| `template.html`, `brochure.css` | The pages, with print styles (A4, no margins). Text is `{{key}}` placeholders. |
| `strings/<lang>.json` | Each edition's text, HTML allowed. Every key of the template must be present. |
| `images/product/<lang>/` | Every picture of the product, per edition: charts with titles and labels in that language, and frames of the editor with its interface in that language. |
| `shots/` | The program that renders `images/product/` (see below). |
| `images/art/` | Illustrations generated with OpenRouter's Image API; `manifest.json` lists each one's model, prompt, settings and cost. |
| `build.py` | Builds the PDFs. |

```bash
python3 docs/brochure/build.py
```

fills the template for each edition and prints it with headless Chrome or Chromium (`--chrome` or
`$CHROME` if it is not found). `--lang ja` builds one edition. `--preview` also writes page images
to `.build/preview/<lang>` (needs `pdftoppm`).

```bash
python3 docs/brochure/build.py --shots --skia-archives Chart/build/_deps/skia-archives
```

first re-renders the product images: it builds `shots/` in `.build/shots` against the plugin's
own chart core, Skia renderer and Dear ImGui editor (the libraries the plugin links), and runs it
once per edition. The sample data's words for each language are in `shots/shots.cpp`.
The charts are exported as the plugin exports them; the editor frames are what a form's chart
area draws, rendered headless. It needs the submodules and CMake; `--skia-archives` reuses
already downloaded skia-pack archives. Run it when the renderer or the editor changes.

Rules for the content:

- Every claim must hold for the release the brochure names; the sources are the README,
  `docs/compatibility.md`, `docs/chart-extensions.md`, `Component/` and the release itself.
- Pictures of the product come only from `shots/`. Generated illustrations show no product
  interface, text or logos, and say so on the last page.
- The charts use sample data, and say so.
- English is the source text. The Japanese, French, German and Spanish editions are translations
  awaiting native-speaker review, like the plugin's own interface texts; they use the plugin's
  interface terms (`Chart/resources/strings`) for menus, panels and chart types.
