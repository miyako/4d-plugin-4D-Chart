// Feature site for 4D Chart: Astro + Starlight, static output for GitHub Pages.
// scripts/sync-content.mjs runs first (npm run build / dev) and writes src/generated/site.json,
// which says which documentation exists; the sidebar shows only what is there.
import fs from 'node:fs';
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';

const data = JSON.parse(fs.readFileSync(new URL('./src/generated/site.json', import.meta.url), 'utf8'));
const has = data.available;
const grammar = JSON.parse(fs.readFileSync(new URL('./src/grammars/4d.json', import.meta.url), 'utf8'));

// GitHub Pages serves a project site under /<repository>/. The Pages workflow passes the
// values actions/configure-pages reports; these defaults match them.
const site = process.env.SITE_ORIGIN || 'https://miyako.github.io';
const base = process.env.SITE_BASE || '/4d-plugin-4D-Chart';

const docs = [{ label: 'Documentation home', slug: 'docs' }];
if (has.manual) docs.push({ label: 'User manual', collapsed: false, items: [{ autogenerate: { directory: 'docs/manual' } }] });
if (has.migration) docs.push({ label: 'Migration guide', collapsed: true, items: [{ autogenerate: { directory: 'docs/migration' } }] });
if (has['tutorial-readme']) docs.push({ label: 'Tutorial project', slug: 'docs/tutorial-project' });
if (has.chartkitClasses) docs.push({ label: 'ChartKit classes', collapsed: true, items: [{ autogenerate: { directory: 'docs/chartkit' } }] });
docs.push({ label: 'Reference', collapsed: true, items: [{ autogenerate: { directory: 'docs/reference' } }] });

export default defineConfig({
  site,
  base,
  trailingSlash: 'always',
  integrations: [
    starlight({
      title: '4D Chart',
      description:
        'Charts for 4D: the classic 4D Chart command language, rebuilt with Skia for macOS and Windows. 14 chart types, an interactive editor, ChartKit classes and PNG, PDF and SVG export.',
      logo: { src: './src/assets/logo.svg', alt: '' },
      favicon: '/favicon.svg',
      social: [{ icon: 'github', label: 'GitHub', href: data.github }],
      editLink: { baseUrl: `${data.github}/edit/main/site/` },
      lastUpdated: false,
      customCss: ['./src/styles/theme.css'],
      components: { Footer: './src/components/Footer.astro', Hero: './src/components/Hero.astro' },
      expressiveCode: {
        shiki: { langs: [grammar] },
        themes: ['github-dark-default', 'github-light-default'],
        styleOverrides: { borderRadius: '0.6rem', codeFontSize: '0.85rem' },
        defaultProps: { wrap: true },
      },
      head: [
        { tag: 'meta', attrs: { property: 'og:image', content: `${site}${base}/gallery/column.png` } },
        { tag: 'meta', attrs: { name: 'twitter:card', content: 'summary_large_image' } },
      ],
      sidebar: [
        {
          label: 'Product',
          items: [
            { label: 'Overview', link: '/' },
            { label: 'Chart types', slug: 'features/chart-types' },
            { label: 'Interactive editor', slug: 'features/editor' },
            { label: 'ChartKit classes', slug: 'features/chartkit' },
            { label: 'Database and print merge', slug: 'features/database' },
            { label: 'Export and printing', slug: 'features/export' },
            { label: 'Tutorial', slug: 'tutorial' },
            { label: 'Download', slug: 'download' },
          ],
        },
        { label: 'Docs', items: docs },
      ],
    }),
  ],
});
