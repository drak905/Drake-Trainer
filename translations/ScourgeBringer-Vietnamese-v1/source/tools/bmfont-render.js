#!/usr/bin/env node
'use strict';
/*
 * Minimal BMFont renderer used to replace baked menu words in common_2.xnb.
 */
const fs = require('fs');
const { PNG } = require('D:/Developer/ScourgeBringer-Vietnamese/work/npmtest/node_modules/pngjs');

function parseBmf(file) {
  const b = fs.readFileSync(file);
  if (b.toString('ascii', 0, 3) !== 'BMF') throw new Error('Not a BMFont file');
  let p = 4;
  const font = { chars: new Map(), kerning: new Map(), lineHeight: 0, base: 0, pages: [] };
  while (p < b.length) {
    const type = b[p++];
    const size = b.readUInt32LE(p); p += 4;
    const end = p + size;
    if (type === 2) {
      font.lineHeight = b.readUInt16LE(p);
      font.base = b.readUInt16LE(p + 2);
      font.scaleW = b.readUInt16LE(p + 4);
      font.scaleH = b.readUInt16LE(p + 6);
    } else if (type === 3) {
      font.pages.push(b.toString('utf8', p, end).replace(/\0+$/, ''));
    } else if (type === 4) {
      for (let q = p; q < end; q += 20) {
        const id = b.readUInt32LE(q);
        font.chars.set(id, {
          x: b.readUInt16LE(q + 4), y: b.readUInt16LE(q + 6),
          w: b.readUInt16LE(q + 8), h: b.readUInt16LE(q + 10),
          xo: b.readInt16LE(q + 12), yo: b.readInt16LE(q + 14),
          xa: b.readInt16LE(q + 16),
        });
      }
    } else if (type === 5) {
      for (let q = p; q < end; q += 10) {
        const first = b.readUInt32LE(q);
        const second = b.readUInt32LE(q + 4);
        const amount = b.readInt16LE(q + 8);
        font.kerning.set(`${first},${second}`, amount);
      }
    }
    p = end;
  }
  return font;
}

function loadAtlas(file) {
  const png = PNG.sync.read(fs.readFileSync(file));
  return png;
}

function renderRaw(text, font, atlas) {
  const glyphs = [];
  let penX = 0;
  let penY = 0;
  let prev = null;
  for (const ch of text) {
    if (ch === '\n') { penX = 0; penY += font.lineHeight; prev = null; continue; }
    const cp = ch.codePointAt(0);
    const g = font.chars.get(cp);
    if (!g) { prev = null; continue; }
    if (prev !== null) penX += font.kerning.get(`${prev},${cp}`) || 0;
    glyphs.push({ g, x: penX, y: penY });
    penX += g.xa;
    prev = cp;
  }
  if (!glyphs.length) return { width: 1, height: 1, pixels: new Uint8ClampedArray(4), baseline: 0 };
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const { g, x, y } of glyphs) {
    minX = Math.min(minX, x + g.xo);
    minY = Math.min(minY, y + g.yo);
    maxX = Math.max(maxX, x + g.xo + g.w);
    maxY = Math.max(maxY, y + g.yo + g.h);
  }
  const width = maxX - minX;
  const height = maxY - minY;
  const pixels = new Uint8ClampedArray(width * height * 4);
  for (const { g, x, y } of glyphs) {
    const dx = x + g.xo - minX;
    const dy = y + g.yo - minY;
    for (let yy = 0; yy < g.h; yy++) {
      for (let xx = 0; xx < g.w; xx++) {
        const si = ((g.y + yy) * atlas.width + (g.x + xx)) * 4;
        const di = ((dy + yy) * width + (dx + xx)) * 4;
        const a = atlas.data[si + 3];
        if (a > pixels[di + 3]) {
          pixels[di] = atlas.data[si];
          pixels[di + 1] = atlas.data[si + 1];
          pixels[di + 2] = atlas.data[si + 2];
          pixels[di + 3] = a;
        }
      }
    }
  }
  return { width, height, pixels, baseline: font.base - minY };
}

function scaleArea(src, sx, sy) {
  const dw = Math.max(1, Math.round(src.width * sx));
  const dh = Math.max(1, Math.round(src.height * sy));
  const out = new Uint8ClampedArray(dw * dh * 4);
  for (let y = 0; y < dh; y++) {
    const y0 = y / sy, y1 = (y + 1) / sy;
    for (let x = 0; x < dw; x++) {
      const x0 = x / sx, x1 = (x + 1) / sx;
      let r = 0, g = 0, b = 0, a = 0, weight = 0;
      for (let yy = Math.floor(y0); yy < Math.ceil(y1); yy++) {
        const wy = Math.min(y1, yy + 1) - Math.max(y0, yy);
        if (wy <= 0) continue;
        for (let xx = Math.floor(x0); xx < Math.ceil(x1); xx++) {
          const wx = Math.min(x1, xx + 1) - Math.max(x0, xx);
          if (wx <= 0) continue;
          const si = (yy * src.width + xx) * 4;
          const w = wx * wy;
          const alpha = src.pixels[si + 3] / 255;
          r += src.pixels[si] * alpha * w;
          g += src.pixels[si + 1] * alpha * w;
          b += src.pixels[si + 2] * alpha * w;
          a += src.pixels[si + 3] * w;
          weight += w;
        }
      }
      const di = (y * dw + x) * 4;
      const aw = a / 255 || 1;
      out[di] = Math.round(r / aw);
      out[di + 1] = Math.round(g / aw);
      out[di + 2] = Math.round(b / aw);
      out[di + 3] = Math.round(a / weight);
    }
  }
  return { width: dw, height: dh, pixels: out, baseline: src.baseline * sy };
}

function colorize(raw, color) {
  const out = new Uint8ClampedArray(raw.pixels);
  for (let i = 0; i < out.length; i += 4) {
    const a = raw.pixels[i + 3];
    out[i] = color[0]; out[i + 1] = color[1]; out[i + 2] = color[2]; out[i + 3] = a;
  }
  return { ...raw, pixels: out };
}

function render(text, font, atlas, { capHeight = 11, color = [255, 255, 255] } = {}) {
  const raw = renderRaw(text, font, atlas);
  const scale = capHeight / 30; // highdef capital letters are 30 px tall
  const scaled = scaleArea(raw, scale, scale);
  return colorize(scaled, color);
}

module.exports = { parseBmf, loadAtlas, render, renderRaw, scaleArea };
