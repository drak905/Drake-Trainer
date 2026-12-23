#!/usr/bin/env node
'use strict';
/*
 * Replace baked Italian menu words in common_2.xnb with Vietnamese ones.
 * By default it uses the game's High definition BMFont. With --gdi it uses the
 * crisper GDI-rendered word sheet from render-gdi-words.ps1.
 */
const fs = require('fs');
const { PNG } = require('D:/Developer/ScourgeBringer-Vietnamese/work/npmtest/node_modules/pngjs');
const { parseBmf, loadAtlas, render } = require('./bmfont-render');
const xnb = require('./xnb');

const root = 'D:/Developer/ScourgeBringer-Vietnamese';
const game = 'D:/EpicGames/Scourgebringer';
const vanillaAtlas = `${game}/Content/common_2.xnb.VANILLA`;
const input = fs.existsSync(vanillaAtlas) ? vanillaAtlas : `${game}/Content/common_2.xnb`;
const config = JSON.parse(fs.readFileSync(`${root}/work/baked-menu-vi.json`, 'utf8'));
const useGdi = process.argv.includes('--gdi');
const info = xnb.decode(input);
const pixels = Buffer.from(info.data);

let font, fontAtlas, gdiSheet, gdiManifest;
if (useGdi) {
  gdiManifest = JSON.parse(fs.readFileSync(`${root}/work/gdi-menu-words.json`, 'utf8'));
  gdiSheet = PNG.sync.read(fs.readFileSync(gdiManifest.sheet));
} else {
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

for (const item of config.items) {
  const color = modeColor(item);
  const rendered = useGdi
    ? renderGdi(item, color)
    : render(item.vi, font, fontAtlas, { capHeight: 10, color });
  const clearX0 = Math.max(0, item.x0 - 1);
  const clearX1 = Math.min(info.width - 1, item.x1 + 1);
  const clearY0 = Math.max(0, item.y0 - 1);
  const clearY1 = Math.min(info.height - 1, item.y1 + 1);
  for (let y = clearY0; y <= clearY1; y++) {
    for (let x = clearX0; x <= clearX1; x++) {
      const i = (y * info.width + x) * 4;
      pixels[i] = pixels[i + 1] = pixels[i + 2] = pixels[i + 3] = 0;
    }
  }
  const pasteX = item.x0;
  const pasteY = Math.round(item.y1 - rendered.baseline + 1);
  for (let y = 0; y < rendered.height; y++) {
    for (let x = 0; x < rendered.width; x++) {
      const si = (y * rendered.width + x) * 4;
      const a = rendered.pixels[si + 3];
      if (!a) continue;
      const dx = pasteX + x, dy = pasteY + y;
      if (dx < 0 || dy < 0 || dx >= info.width || dy >= info.height) continue;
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
  console.log(`${item.name}: ${item.vi} -> (${pasteX},${pasteY}) ${rendered.width}x${rendered.height}`);
}

const output = xnb.encode(info, pixels);
fs.writeFileSync(`${root}/work/common_2-vi.xnb`, output);

// Decode the new file and verify the texture data survived the round trip.
const check = xnb.decode(`${root}/work/common_2-vi.xnb`);
if (!check.data.equals(pixels)) throw new Error('Round-trip verification failed');

// Save the modified atlas and a crop of the menu row for visual inspection.
const png = new PNG({ width: info.width, height: info.height });
pixels.copy(png.data);
fs.writeFileSync(`${root}/work/textures/common_2-vi.png`, PNG.sync.write(png));
const cropY = 1080, cropH = 40, cropW = 1300;
const crop = new PNG({ width: cropW, height: cropH });
for (let y = 0; y < cropH; y++) {
  for (let x = 0; x < cropW; x++) {
    const si = ((cropY + y) * info.width + x) * 4;
    const di = (y * cropW + x) * 4;
    crop.data[di] = pixels[si];
    crop.data[di + 1] = pixels[si + 1];
    crop.data[di + 2] = pixels[si + 2];
    crop.data[di + 3] = 255;
  }
}
fs.writeFileSync(`${root}/work/textures/common_2-vi-menu-row.png`, PNG.sync.write(crop));
console.log('Wrote common_2-vi.xnb', output.length, 'bytes');
