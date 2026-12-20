# 4D Chart feature site

The product site for 4D Chart, published to GitHub Pages at
<https://miyako.github.io/4d-plugin-4D-Chart/> by the **Site** workflow
(`.github/workflows/pages.yml`, manual only).

## Why Astro + Starlight

- **Markdown first.** The manual (`docs/manual/`), the migration guide (`docs/migration/`), the
  reference documents and the ChartKit class docs are plain Markdown in the repository. Starlight
  renders them as they are, with a sidebar, a table of contents, search (Pagefind, built at
  build time) and light and dark modes, with no server.
- **Custom pages where they matter.** The landing and feature pages are MDX with a few Astro
  components (hero, gallery, download cards), so the product pages can look like a product site
  while the docs stay docs.
- **Static and small.** The output is plain HTML and CSS with a little JavaScript (search, theme
  switch, the gallery's lightbox). Images are resized to WebP at build time.
- **Maintained.** MkDocs Material, the other candidate in `docs/PLAN-LAUNCH.md`, is in
  maintenance mode; Starlight is actively developed and already has the i18n support the
  Japanese edition will need.

The source lives in `site/`, a top-level folder of its own, so the Node toolchain stays out of
the plugin's build and out of the pipeline's managed files.

## Layout

| Path | What |
|---|---|
| `src/content/docs/` | Hand-written pages: `index.mdx` (landing), `features/*`, `tutorial`, `download`, `docs/index` |
| `src/components/` | Hero, gallery, figure, downloads, icons, footer |
| `src/styles/theme.css` | Colours (both modes), layout of the landing and feature components |
| `src/assets/art/` | Decorative AI-generated art, with `MANIFEST.json` (model and prompt of each image) |
| `public/gallery/` | Charts and screenshots **rendered by the plugin** (see below), with `gallery.json` |
| `gallery/` | `render_gallery.cpp`, built against the plugin's `chart_core`, `chart_render` and `chart_ui` |
| `scripts/sync-content.mjs` | Copies the repository's docs into the site before each build |
| `scripts/check-links.mjs` | Fails the build on a broken internal link or a missing image |

## Content pulled from the repository

`npm run build` and `npm run dev` first run `scripts/sync-content.mjs`, which copies:

- `docs/manual/**` → `/docs/manual/`, `docs/migration/**` → `/docs/migration/`
- `docs/compatibility.md`, `docs/chart-extensions.md`, `docs/legacy-formats.md` → `/docs/reference/`
- `Component/ChartKit/Documentation/Classes/*.md` → `/docs/chartkit/`
- `Samples/ChartTutorial/README.md` → `/docs/tutorial-project/`
- `docs/brochure/4D-Chart-brochure.pdf` → `/downloads/4D-Chart-brochure.pdf`

Titles come from frontmatter or the first `# Heading`; `README.md` becomes a section's index;
numeric filename prefixes (`01-…`) order the sidebar; relative links to other synced documents
become site links, and links to anything else in the repository become GitHub links. A source
that does not exist yet gets an "in preparation" page and is left out of the sidebar, and the
brochure button stays a "coming soon" card, so the site always builds. The copies are ignored by
Git (`site/.gitignore`); edit the originals.

To try the site with content from another checkout: `CHART_REPO=/path/to/checkout npm run build`.

## The gallery is real plugin output

`scripts/render-gallery.sh` builds `gallery/render_gallery.cpp` with the plugin's own CMake
targets (never the plugin bundle) and writes `public/gallery/`: each chart is a document built
with the same API the `CT` commands use, exported by the plugin's Skia renderer (PNG at 2x, and
SVG for a few), and the editor screenshots are frames of the plugin's own editor rendered
offscreen. The images are committed so the site builds without a C++ toolchain; the Site workflow
renders them again on macOS before each deploy, so they match the code being published.

```sh
site/scripts/render-gallery.sh   # macOS; set SKIA_ARCHIVE_DIR to reuse downloaded Skia archives
```

## Working on it

```sh
cd site
npm ci
npm run dev       # http://localhost:4321/4d-plugin-4D-Chart/
npm run build     # sync, build into dist/, check links
npm run preview
```

Node 22.23 or later. `SITE_ORIGIN` and `SITE_BASE` override the GitHub Pages URL (the workflow
passes the values `actions/configure-pages` reports).

## Publishing

The **Site** workflow runs only when started by hand (`workflow_dispatch`). Before the first run,
a repository admin sets **Settings → Pages → Build and deployment → Source** to **GitHub
Actions**. The workflow deploys through the existing `github-pages` environment.
