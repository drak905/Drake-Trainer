#!/usr/bin/env node
'use strict';
/*
 * Replace baked Italian menu words in common_2.xnb with Vietnamese ones.
 * Modes:
 *   --pixel (default / release): crisp hand-tuned Vietnamese pixel font
 *           strictly fitted inside each vanilla sprite rectangle [x0..x1, y0..y1].
 *   --gdi: legacy GDI Tahoma renderer (kept for reference).
 *   default without flags: BMFont renderer.
 */
const fs = require('fs');
const { PNG } = require('D:/Developer/ScourgeBringer-Vietnamese/work/npmtest/node_modules/pngjs');
const { parseBmf, loadAtlas, render } = require('./bmfont-render');
const { renderPixelText } = require('./pixel-font');
const xnb = require('./xnb');

const root = 'D:/Developer/ScourgeBringer-Vietnamese';
const game = 'D:/EpicGames/Scourgebringer';
const workVanilla = `${root}/work/real-common_2.original.xnb`;
const vanillaAtlas = `${game}/Content/common_2.xnb.VANILLA`;
const input = fs.existsSync(workVanilla) ? workVanilla
  : (fs.existsSync(vanillaAtlas) ? vanillaAtlas : `${game}/Content/common_2.xnb`);
const config = JSON.parse(fs.readFileSync(`${root}/work/baked-menu-vi.json`, 'utf8'));
const usePixel = process.argv.includes('--pixel');
const useGdi = process.argv.includes('--gdi');
const info = xnb.decode(input);
const original = Buffer.from(info.data);
const pixels = Buffer.from(info.data);

let font, fontAtlas, gdiSheet, gdiManifest;
if (useGdi) {
  gdiManifest = JSON.parse(fs.readFileSync(`${root}/work/gdi-menu-words.json`, 'utf8'));
  gdiSheet = PNG.sync.read(fs.readFileSync(gdiManifest.sheet));
} else if (!usePixel) {
  font = parseBmf(`${game}/Content/Fonts/highdef.fnt`);
  fontAtlas = loadAtlas(`${root}/work/textures/highdef_00.png`);
}

function modeColor(item) {
  const counts = new Map();
  for (let y = item.y0; y <= item.y1; y++) {
    for (let x = item.x0; x <= item.x1; x++) {
      const i = (y * info.width + x) * 4;
      if (pixels[i + 3] > 200) {
        const key = `${pixels[i]},${pixels[i + 1]},${pixels[i + 2]}`;
        counts.set(key, (counts.get(key) || 0) + 1);
      }
    }
  }
  const best = [...counts.entries()].sort((a, b) => b[1] - a[1])[0];
  return best ? best[0].split(',').map(Number) : [255, 255, 255];
}

function renderGdi(item, color) {
  const entry = gdiManifest.entries.find(e => e.name === item.name);
  if (!entry) throw new Error('No GDI sheet entry for ' + item.name);
  const out = new Uint8ClampedArray(entry.w * entry.h * 4);
  for (let y = 0; y < entry.h; y++) {
    for (let x = 0; x < entry.w; x++) {
      const si = ((entry.y + y) * gdiSheet.width + (entry.x + x)) * 4;
      const alpha = Math.max(gdiSheet.data[si], gdiSheet.data[si + 1], gdiSheet.data[si + 2]);
      const di = (y * entry.w + x) * 4;
      out[di] = color[0];
      out[di + 1] = color[1];
      out[di + 2] = color[2];
      out[di + 3] = alpha;
    }
  }
  return { width: entry.w, height: entry.h, pixels: out, baseline: entry.baseline ?? gdiManifest.baseline };
}

function renderFittedPixel(item, color) {
  const boxW = item.x1 - item.x0 + 1;
  const boxH = item.y1 - item.y0 + 1;
  const attempts = item.variant === '5x'
    ? [
        { variant: '5x', gap: 1, spaceWidth: 2 },
        { variant: '5x', gap: 1, spaceWidth: 1 },
        { variant: '5x', gap: 0, spaceWidth: 2 },
      ]
    : [
        { variant: '6x', gap: 1, spaceWidth: 3 },
        { variant: '6x', gap: 1, spaceWidth: 2 },
        { variant: '6x-tight', gap: 1, spaceWidth: 3 },
        { variant: '6x-tight', gap: 1, spaceWidth: 2 },
        { variant: '6x-tight', gap: 1, spaceWidth: 1 },
        { variant: '6x-tight', gap: 1, spaceWidth: 1, hornOverhang: false },
      ];
  let last = null;
  for (const opts of attempts) {
    const r = renderPixelText(item.vi, { ...opts, color });
    last = { r, opts };
    if (r.width <= boxW && r.height <= boxH) {
      return { ...r, chosen: opts };
    }
  }
  throw new Error(`${item.name} "${item.vi}" cannot fit in ${boxW}x${boxH} (smallest was ${last.r.width}x${last.r.height} with ${JSON.stringify(last.opts)})`);
}

for (const item of config.items) {
  const color = modeColor(item);
  // Clear strictly the exact vanilla bounding box (no collateral clearing outside box,
  // except on safe 1px horizontal/vertical interior of skill-tree/ordeal-continue which already span y=1085..1098).
  const clearX0 = item.x0;
  const clearX1 = item.x1;
  const clearY0 = item.y0;
  const clearY1 = item.y1;
  for (let y = clearY0; y <= clearY1; y++) {
    for (let x = clearX0; x <= clearX1; x++) {
      const i = (y * info.width + x) * 4;
      pixels[i] = pixels[i + 1] = pixels[i + 2] = pixels[i + 3] = 0;
    }
  }

  let rendered, pasteX, pasteY;
  if (usePixel) {
    rendered = renderFittedPixel(item, color);
    pasteX = item.x0;
    // Align bottom of the 11px/8px pixel box to item.y1 so 12px/14px boxes get extra headroom above!
    pasteY = item.y1 - rendered.height + 1;
    if (pasteY < item.y0) throw new Error(`${item.name}: pasteY ${pasteY} < y0 ${item.y0}`);
  } else if (useGdi) {
    rendered = renderGdi(item, color);
    pasteX = item.x0;
    pasteY = Math.round(item.y1 - rendered.baseline + 1);
  } else {
    rendered = render(item.vi, font, fontAtlas, { capHeight: 10, color });
    pasteX = item.x0;
    pasteY = Math.round(item.y1 - rendered.baseline + 1);
  }

  for (let y = 0; y < rendered.height; y++) {
    for (let x = 0; x < rendered.width; x++) {
      const si = (y * rendered.width + x) * 4;
      const a = rendered.pixels[si + 3];
      if (!a) continue;
      const dx = pasteX + x, dy = pasteY + y;
      if (dx < 0 || dy < 0 || dx >= info.width || dy >= info.height) continue;
      if (usePixel && (dx < item.x0 || dx > item.x1 || dy < item.y0 || dy > item.y1)) {
        throw new Error(`${item.name}: pixel (${dx},${dy}) overflowed box [${item.x0}..${item.x1}, ${item.y0}..${item.y1}]`);
      }
      const di = (dy * info.width + dx) * 4;
      const srcA = a / 255;
      const dstA = pixels[di + 3] / 255;
      const outA = srcA + dstA * (1 - srcA);
      for (let k = 0; k < 3; k++) {
        pixels[di + k] = Math.round((rendered.pixels[si + k] * srcA + pixels[di + k] * dstA * (1 - srcA)) / (outA || 1));
      }
      pixels[di + 3] = Math.round(outA * 255);
    }
  }
  const tag = rendered.chosen ? ` [${rendered.chosen.variant} gap=${rendered.chosen.gap} sp=${rendered.chosen.spaceWidth}]` : '';
  console.log(`${item.name}: ${item.vi} -> (${pasteX},${pasteY}) ${rendered.width}x${rendered.height} in ${item.x1 - item.x0 + 1}x${item.y1 - item.y0 + 1}${tag}`);
}

// Verify untouched pixels outside item boxes are byte-identical to vanilla
let outsideDiff = 0;
for (let y = 0; y < info.height; y++) {
  for (let x = 0; x < info.width; x++) {
    const i = (y * info.width + x) * 4;
    if (pixels[i] === original[i] && pixels[i + 1] === original[i + 1] && pixels[i + 2] === original[i + 2] && pixels[i + 3] === original[i + 3]) continue;
    const inside = config.items.some(it => x >= it.x0 && x <= it.x1 && y >= it.y0 && y <= it.y1);
    if (!inside) outsideDiff++;
  }
}
if (usePixel && outsideDiff > 0) throw new Error(`Modified ${outsideDiff} pixels outside item boxes!`);

const output = xnb.encode(info, pixels);
fs.writeFileSync(`${root}/work/common_2-vi.xnb`, output);

const check = xnb.decode(`${root}/work/common_2-vi.xnb`);
if (!check.data.equals(pixels)) throw new Error('Round-trip verification failed');

// Save full atlas + zoomed dark-background previews for visual inspection
const png = new PNG({ width: info.width, height: info.height });
pixels.copy(png.data);
fs.writeFileSync(`${root}/work/textures/common_2-vi.png`, PNG.sync.write(png));

function saveZoom(file, x0, y0, w, h, scale, bg = [31, 24, 51]) {
  const out = new PNG({ width: w * scale, height: h * scale });
  for (let y = 0; y < h * scale; y++) {
    for (let x = 0; x < w * scale; x++) {
      const si = ((y0 + Math.floor(y / scale)) * info.width + (x0 + Math.floor(x / scale))) * 4;
      const di = (y * w * scale + x) * 4;
      const a = pixels[si + 3] / 255;
      for (let k = 0; k < 3; k++) out.data[di + k] = Math.round(pixels[si + k] * a + bg[k] * (1 - a));
      out.data[di + 3] = 255;
    }
  }
  fs.writeFileSync(`${root}/work/textures/${file}`, PNG.sync.write(out));
}

saveZoom('common_2-vi-menu-row-8x.png', 0, 1084, 1020, 18, 4);
saveZoom('common_2-vi-quit-save-8x.png', 300, 1790, 114, 15, 6);
saveZoom('common_2-vi-realms-4x.png', 0, 1438, 1420, 16, 3);
saveZoom('common_2-vi-pab-6x.png', 485, 130, 92, 12, 6);
console.log('Wrote common_2-vi.xnb', output.length, 'bytes (outsideDiff=' + outsideDiff + ')');
