#!/usr/bin/env node
'use strict';
/*
 * Translate the baked English controls diagram in common_3.xnb into Vietnamese.
 * Uses the GDI-rendered sheet produced by render-gdi-words.ps1 from controls-vi.json.
 */
const fs = require('fs');
const { PNG } = require('D:/Developer/ScourgeBringer-Vietnamese/work/npmtest/node_modules/pngjs');
const xnb = require('./xnb');
const { renderPixelText } = require('./pixel-font');

const root = 'D:/Developer/ScourgeBringer-Vietnamese';
const game = 'D:/EpicGames/Scourgebringer';
const workVanilla = `${root}/work/real-common_3.original.xnb`;
const gameVanilla = `${game}/Content/common_3.xnb.VANILLA`;
const input = fs.existsSync(workVanilla) ? workVanilla
  : (fs.existsSync(gameVanilla) ? gameVanilla : `${game}/Content/common_3.xnb`);

const config = JSON.parse(fs.readFileSync(`${root}/work/controls-vi.json`, 'utf8'));
const manifest = JSON.parse(fs.readFileSync(`${root}/work/gdi-controls-words.json`, 'utf8'));
const sheet = PNG.sync.read(fs.readFileSync(`${root}/work/gdi-controls-words.png`));
const info = xnb.decode(input);
const original = Buffer.from(info.data);
const pixels = Buffer.from(info.data);
const W = info.width;
const RED = [201, 48, 56];
const EDGE = [84, 37, 56];

function setPixel(x, y, c, a = 255) {
  if (x < 0 || y < 0 || x >= W || y >= info.height) return;
  const i = (y * W + x) * 4;
  pixels[i] = c[0]; pixels[i + 1] = c[1]; pixels[i + 2] = c[2]; pixels[i + 3] = a;
}

function clearRect(x0, x1, y0, y1) {
  for (let y = Math.max(0, y0); y <= Math.min(info.height - 1, y1); y++) {
    for (let x = Math.max(0, x0); x <= Math.min(W - 1, x1); x++) {
      const i = (y * W + x) * 4;
      pixels[i] = pixels[i + 1] = pixels[i + 2] = pixels[i + 3] = 0;
    }
  }
}

function renderEntry(item) {
  if (item.renderer === 'pixel') {
    const color = item.color || [255, 255, 255];
    const r = renderPixelText(item.vi, { variant: '6x-tight', color, gap: 1, spaceWidth: 2 });
    return { width: r.width, height: r.height, pixels: r.pixels, baseline: 9, text: item.vi };
  }
  const entry = manifest.entries.find(e => e.name === item.name);
  if (!entry) throw new Error('No controls GDI entry for ' + item.name);
  const color = item.color || [255, 255, 255];
  const out = new Uint8ClampedArray(entry.w * entry.h * 4);
  for (let y = 0; y < entry.h; y++) {
    for (let x = 0; x < entry.w; x++) {
      const si = ((entry.y + y) * sheet.width + (entry.x + x)) * 4;
      const alpha = Math.max(sheet.data[si], sheet.data[si + 1], sheet.data[si + 2]);
      const di = (y * entry.w + x) * 4;
      out[di] = color[0]; out[di + 1] = color[1]; out[di + 2] = color[2]; out[di + 3] = alpha;
    }
  }
  return { width: entry.w, height: entry.h, pixels: out, baseline: entry.baseline, text: entry.text };
}

function composite(item, rendered) {
  const pasteX = item.placeX ?? item.x0;
  const pasteY = item.baselineY - rendered.baseline + 1;
  for (let y = 0; y < rendered.height; y++) {
    for (let x = 0; x < rendered.width; x++) {
      const si = (y * rendered.width + x) * 4;
      const a = rendered.pixels[si + 3];
      if (!a) continue;
      const dx = pasteX + x, dy = pasteY + y;
      if (dx < 0 || dy < 0 || dx >= W || dy >= info.height) continue;
      const di = (dy * W + dx) * 4;
      const srcA = a / 255;
      const dstA = pixels[di + 3] / 255;
      const outA = srcA + dstA * (1 - srcA);
      for (let k = 0; k < 3; k++) {
        pixels[di + k] = Math.round((rendered.pixels[si + k] * srcA + pixels[di + k] * dstA * (1 - srcA)) / (outA || 1));
      }
      pixels[di + 3] = Math.round(outA * 255);
    }
  }
  return { x: pasteX, y: pasteY };
}

// Pass 1: clear the English glyphs without touching the connector lines.
for (const item of config.items) {
  if (item.growButton) continue;
  clearRect(item.x0 - 1, item.x1 + 1, item.y0 - 1, item.y1 + 1);
}

// Pass 2: rebuild the CONTINUE button wider, preserving its icon.
const buttonItem = config.items.find(i => i.growButton);
if (buttonItem) {
  const rendered = renderEntry(buttonItem);
  const newLeft = (buttonItem.placeX ?? buttonItem.x0) - 2;
  const top = 876, bottom = 889, right = 1378;
  // Snapshot the dark icon and its anti-aliased pixels. The old E ends at x1362;
  // the icon occupies x1366-1374.
  const iconPixels = [];
  for (let y = 877; y <= 887; y++) {
    for (let x = 1365; x <= 1376; x++) {
      const i = (y * W + x) * 4;
      const a = original[i + 3];
      if (!a) continue;
      const isRed = original[i] === RED[0] && original[i + 1] === RED[1] && original[i + 2] === RED[2];
      if (!isRed) iconPixels.push({ x, y, c: [original[i], original[i + 1], original[i + 2]], a });
    }
  }
  for (let y = top; y <= bottom; y++) {
    for (let x = newLeft; x <= right; x++) setPixel(x, y, RED, 255);
  }
  setPixel(newLeft, top, EDGE, 255);
  setPixel(right, bottom, EDGE, 255);
  for (const p of iconPixels) setPixel(p.x, p.y, p.c, p.a);
  const at = composite(buttonItem, rendered);
  console.log(`${buttonItem.name}: ${buttonItem.vi} -> button x${newLeft}-${right} y${top}-${bottom}, text (${at.x},${at.y}) ${rendered.width}x${rendered.height}`);
}

// Pass 3: composite all other labels.
for (const item of config.items) {
  if (item.growButton) continue;
  const rendered = renderEntry(item);
  const at = composite(item, rendered);
  console.log(`${item.name}: ${item.vi} -> (${at.x},${at.y}) ${rendered.width}x${rendered.height}`);
}

const output = xnb.encode(info, pixels);
fs.writeFileSync(`${root}/work/common_3-vi.xnb`, output);

// Verify the XNB round trip and save previews.
const check = xnb.decode(`${root}/work/common_3-vi.xnb`);
if (!check.data.equals(pixels)) throw new Error('common_3 round-trip verification failed');

const png = new PNG({ width: W, height: info.height });
pixels.copy(png.data);
fs.writeFileSync(`${root}/work/textures/common_3-vi.png`, PNG.sync.write(png));

function crop(name, x0, y0, w, h, scale, bg) {
  const out = new PNG({ width: w * scale, height: h * scale });
  for (let y = 0; y < h * scale; y++) {
    for (let x = 0; x < w * scale; x++) {
      const si = ((y0 + Math.floor(y / scale)) * W + (x0 + Math.floor(x / scale))) * 4;
      const di = (y * w * scale + x) * 4;
      const a = pixels[si + 3] / 255;
      for (let k = 0; k < 3; k++) out.data[di + k] = Math.round(pixels[si + k] * a + bg[k] * (1 - a));
      out.data[di + 3] = 255;
    }
  }
  fs.writeFileSync(`${root}/work/textures/${name}`, PNG.sync.write(out));
}
crop('common_3-vi-controls.png', 1170, 722, 220, 190, 1, [18, 14, 28]);
crop('common_3-vi-controls-5x.png', 1170, 722, 220, 190, 5, [18, 14, 28]);
console.log('Wrote common_3-vi.xnb', output.length, 'bytes');
