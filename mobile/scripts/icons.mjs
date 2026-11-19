import { readFile, writeFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';
import { initWasm, Resvg } from '@resvg/resvg-wasm';

const root = dirname(dirname(fileURLToPath(import.meta.url)));
const assets = join(root, 'assets');
const svgPath = join(assets, 'icon.svg');
const wasmPath = join(root, 'node_modules/@resvg/resvg-wasm/index_bg.wasm');
const source = await readFile(svgPath, 'utf8');

await initWasm(await readFile(wasmPath));

async function render(name, svg, width) {
  const renderer = new Resvg(svg, { fitTo: { mode: 'width', value: width } });
  const image = renderer.render();
  await writeFile(join(assets, name), image.asPng());
  image.free();
  renderer.free();
}

const transparentMark = source.replace(/<rect id="background"[^>]*\/>/, '');
await render('icon.png', source, 1024);
await render('adaptive-icon.png', transparentMark, 1024);
await render('splash.png', transparentMark, 1024);
