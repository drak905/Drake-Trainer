#!/usr/bin/env node
'use strict';
/*
 * Translate the baked English feedback overlay in feedback.xnb into Vietnamese.
 * feedback.xnb is a flat white mask: white shapes/text with transparent cutouts.
 * Cutout labels (buttons, SEND) are rebuilt by filling the white area and
 * punching new GDI-rendered glyph holes. Plain text (info lines, big titles)
 * is cleared and redrawn as white glyph pixels. Uses the GDI sheet produced by
 * render-gdi-words.ps1 from feedback-vi.json.
 */
const fs = require('fs');
const { PNG } = require('D:/Developer/ScourgeBringer-Vietnamese/work/npmtest/node_modules/pngjs');
const xnb = require('./xnb');

const root = 'D:/Developer/ScourgeBringer-Vietnamese';
const game = 'D:/EpicGames/Scourgebringer';
const workVanilla = `${root}/work/real-feedback.original.xnb`;
const gameVanilla = `${game}/Content/feedback.xnb.VANILLA`;
const input = fs.existsSync(workVanilla) ? workVanilla
  : (fs.existsSync(gameVanilla) ? gameVanilla : `${game}/Content/feedback.xnb`);

const config = JSON.parse(fs.readFileSync(`${root}/work/feedback-vi.json`, 'utf8'));
const manifest = JSON.parse(fs.readFileSync(`${root}/work/gdi-feedback-words.json`, 'utf8'));
const sheet = PNG.sync.read(fs.readFileSync(`${root}/work/gdi-feedback-words.png`));
const info = xnb.decode(input);
const original = Buffer.from(info.data);
const pixels = Buffer.from(info.data);
const W = info.width, H = info.height;
const WHITE = [255, 255, 255];

function setPixel(x, y, c, a) {
  if (x < 0 || y < 0 || x >= W || y >= H) throw new Error(`Pixel out of bounds: ${x},${y}`);
  const i = (y * W + x) * 4;
  pixels[i] = c[0]; pixels[i + 1] = c[1]; pixels[i + 2] = c[2]; pixels[i + 3] = a;
}

function fillWhite(x0, x1, y0, y1) {
  for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) setPixel(x, y, WHITE, 255);
}

function clearRect(x0, x1, y0, y1) {
  for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) {
    const i = (y * W + x) * 4;
    pixels[i] = pixels[i + 1] = pixels[i + 2] = pixels[i + 3] = 0;
  }
}

function renderEntry(item) {
  const entry = manifest.entries.find(e => e.name === item.name);
  if (!entry) throw new Error('No feedback GDI entry for ' + item.name);
  const out = new Uint8ClampedArray(entry.w * entry.h);
  let ix0 = Infinity, ix1 = -1, iy0 = Infinity, iy1 = -1;
  for (let y = 0; y < entry.h; y++) {
    for (let x = 0; x < entry.w; x++) {
      const si = ((entry.y + y) * sheet.width + (entry.x + x)) * 4;
      const alpha = Math.max(sheet.data[si], sheet.data[si + 1], sheet.data[si + 2]);
      out[y * entry.w + x] = alpha;
      if (alpha > 0) {
        if (x < ix0) ix0 = x;
        if (x > ix1) ix1 = x;
        if (y < iy0) iy0 = y;
        if (y > iy1) iy1 = y;
      }
    }
  }
  if (ix1 < 0) throw new Error('Empty GDI render for ' + item.name);
  return {
    alpha: out, width: entry.w, height: entry.h, baseline: entry.baseline,
    inkX0: ix0, inkX1: ix1, inkY0: iy0, inkY1: iy1, text: entry.text,
  };
}

function layout(item, rendered) {
  const box = item.box;
  if (box) {
    const bw = box[1] - box[0] + 1;
    const inkW = rendered.inkX1 - rendered.inkX0 + 1;
    const targetX = box[0] + Math.floor((bw - inkW) / 2);
    return { pasteX: targetX - rendered.inkX0, pasteY: item.baselineY - rendered.baseline + 1 };
  }
  return { pasteX: item.placeX - rendered.inkX0, pasteY: item.baselineY - rendered.baseline + 1 };
}

function inkBounds(dest, rendered) {
  const top = dest.pasteY + rendered.inkY0;
  const bottom = dest.pasteY + rendered.inkY1;
  const left = dest.pasteX + rendered.inkX0;
  const right = dest.pasteX + rendered.inkX1;
  return { top, bottom, left, right };
}

// 1. Clear the old info block and big titles.
for (const [x0, x1, y0, y1] of config.clear) clearRect(x0, x1, y0, y1);

// 2. Move the F1 keycap intact (white key + F1 cutout) to its new position.
let kc = config.keycap;
if (kc) {
  const [kx0, kx1, ky0, ky1] = kc.box;
  const snap = [];
  for (let y = ky0; y <= ky1; y++) {
    for (let x = kx0; x <= kx1; x++) {
      const i = (y * W + x) * 4;
      snap.push({ x, y, c: [original[i], original[i + 1], original[i + 2]], a: original[i + 3] });
    }
  }
  for (const p of snap) setPixel(kc.x + (p.x - kx0), kc.y + (p.y - ky0), p.c, p.a);
  console.log(`keycap: (${kx0},${ky0})-(${kx1},${ky1}) -> (${kc.x},${kc.y})`);
}

// 3. Rebuild the cutout buttons (fill white, punch alpha holes) and draw plain text.
for (const item of config.items) {
  const rendered = renderEntry(item);
  const dest = layout(item, rendered);
  const bounds = inkBounds(dest, rendered);
  if (item.kind === 'cutout' || item.kind === 'send') {
    const [bx0, bx1, by0, by1] = item.box;
    fillWhite(bx0, bx1, by0, by1);
    if (bounds.left < bx0 || bounds.right > bx1 || bounds.top < by0 || bounds.bottom > by1) {
      throw new Error(`${item.name}: ink ${JSON.stringify(bounds)} overflows box ${JSON.stringify(item.box)}`);
    }
    for (let y = 0; y < rendered.height; y++) {
      for (let x = 0; x < rendered.width; x++) {
        const a = rendered.alpha[y * rendered.width + x];
        if (!a) continue;
        const dx = dest.pasteX + x, dy = dest.pasteY + y;
        setPixel(dx, dy, WHITE, 255 - a);
      }
    }
  } else {
    // Plain white glyphs on transparent background.
    for (let y = 0; y < rendered.height; y++) {
      for (let x = 0; x < rendered.width; x++) {
        const a = rendered.alpha[y * rendered.width + x];
        if (!a) continue;
        const dx = dest.pasteX + x, dy = dest.pasteY + y;
        setPixel(dx, dy, WHITE, a);
      }
    }
  }
  console.log(`${item.name}: ${item.vi} -> ink x${bounds.left}-${bounds.right} y${bounds.top}-${bounds.bottom} (${rendered.text})`);
}

const output = xnb.encode(info, pixels);
fs.writeFileSync(`${root}/work/feedback-vi.xnb`, output);

// Verify the XNB round trip and that untouched pixels are preserved.
const check = xnb.decode(`${root}/work/feedback-vi.xnb`);
if (!check.data.equals(pixels)) throw new Error('feedback round-trip verification failed');
let changed = 0;
for (let i = 0; i < pixels.length; i += 4) {
  if (pixels[i] !== original[i] || pixels[i + 1] !== original[i + 1] || pixels[i + 2] !== original[i + 2] || pixels[i + 3] !== original[i + 3]) changed++;
}
console.log(`Changed ${changed} pixels of ${W * H}.`);

const png = new PNG({ width: W, height: H });
pixels.copy(png.data);
fs.writeFileSync(`${root}/work/textures/feedback-vi.png`, PNG.sync.write(png));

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
crop('feedback-vi-full-6x.png', 0, 0, 256, 64, 6, [31, 24, 51]);
crop('feedback-vi-left-8x.png', 0, 0, 120, 64, 8, [31, 24, 51]);
crop('feedback-vi-right-8x.png', 108, 0, 148, 64, 8, [31, 24, 51]);
console.log('Wrote feedback-vi.xnb', output.length, 'bytes');
