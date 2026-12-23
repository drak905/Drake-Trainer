#!/usr/bin/env node
'use strict';
/*
 * Verify that highdef.fnt metrics and the highdef_00.xnb texture atlas agree:
 * every listed character must have a non-empty pixel rectangle.
 */
const fs = require('fs');

function lz4BlockDecompress(src, expectedSize) {
  const dst = Buffer.alloc(expectedSize);
  let sp = 0, dp = 0;
  while (sp < src.length) {
    const token = src[sp++];
    let literals = token >>> 4;
    if (literals === 15) {
      let b;
      do { b = src[sp++]; literals += b; } while (b === 255);
    }
    src.copy(dst, dp, sp, sp + literals);
    sp += literals; dp += literals;
    if (sp >= src.length) break;
    const offset = src[sp] | (src[sp + 1] << 8);
    sp += 2;
    if (offset === 0) throw new Error('Invalid LZ4 offset 0');
    let match = (token & 0x0f) + 4;
    if ((token & 0x0f) === 15) {
      let b;
      do { b = src[sp++]; match += b; } while (b === 255);
    }
    let mp = dp - offset;
    for (let i = 0; i < match; i++) dst[dp++] = dst[mp++];
  }
  if (dp !== expectedSize) throw new Error(`LZ4 output ${dp}, expected ${expectedSize}`);
  return dst;
}

function read7(buf, pos) {
  let value = 0, shift = 0;
  for (;;) {
    const b = buf[pos++];
    value |= (b & 0x7f) << shift;
    if (!(b & 0x80)) return [value, pos];
    shift += 7;
  }
}

const xnbPath = 'D:/EpicGames/Scourgebringer/Content/Fonts/highdef_00.xnb';
const fntPath = 'D:/EpicGames/Scourgebringer/Content/Fonts/highdef.fnt';
const xnb = fs.readFileSync(xnbPath);
if (xnb.toString('ascii', 0, 3) !== 'XNB') throw new Error('Not an XNB file');
const compressed = (xnb[5] & 0x80) !== 0 || (xnb[5] & 0x40) !== 0;
let payload;
if (compressed) {
  const decompressedSize = xnb.readUInt32LE(10);
  payload = lz4BlockDecompress(xnb.subarray(14), decompressedSize);
} else {
  payload = xnb.subarray(10);
}
let pos = 0;
if (payload[0] === 1) pos = 1; // MonoGame XNB v5 type-reader count
let length;
[length, pos] = read7(payload, pos);
const reader = payload.toString('utf8', pos, pos + length); pos += length;
const readerVersion = payload.readInt32LE(pos); pos += 4;
let sharedResourceCount;
[sharedResourceCount, pos] = read7(payload, pos);
const surfaceFormat = payload.readInt32LE(pos); pos += 4;
pos += 1; // engine-specific texture flag byte
const width = payload.readInt32LE(pos); pos += 4;
const height = payload.readInt32LE(pos); pos += 4;
const mipCount = payload.readInt32LE(pos); pos += 4;
const dataSize = payload.readInt32LE(pos); pos += 4;
console.log(`reader=${reader} v${readerVersion} shared=${sharedResourceCount} format=${surfaceFormat} ${width}x${height} mips=${mipCount} data=${dataSize}`);
if (dataSize !== width * height * 4) throw new Error('Unexpected texture data size (expected 32-bit RGBA/BGRA)');

const fnt = fs.readFileSync(fntPath);
let p = 4;
const glyphs = new Map();
while (p < fnt.length) {
  const type = fnt[p++];
  const size = fnt.readUInt32LE(p); p += 4;
  const end = p + size;
  if (type === 4) {
    for (let q = p; q < end; q += 20) {
      glyphs.set(fnt.readUInt32LE(q), {
        x: fnt.readUInt16LE(q + 4), y: fnt.readUInt16LE(q + 6),
        w: fnt.readUInt16LE(q + 8), h: fnt.readUInt16LE(q + 10),
      });
    }
  }
  p = end;
}

function pixelAlpha(x, y) {
  return payload[pos + (y * width + x) * 4 + 3];
}
function inkCount(g) {
  let n = 0;
  for (let y = g.y; y < g.y + g.h; y++) {
    for (let x = g.x; x < g.x + g.w; x++) if (pixelAlpha(x, y) > 0) n++;
  }
  return n;
}

const viChars = [...new Set('ĂăĐđĨĩŨũƠơƯưẠạẸẹỈỉỊịỌọỎỏỐốỒồỔổỖỗỘộỚớỜờỞởỠỡỢợỤụỦủỨứỪừỬửỮữỰựỲỳỴỵỶỷỸỹÀÁÂÃÈÉÊÌÍÒÓÔÕÙÚÝàáâãèéêìíòóôõùúý')];
const missing = [];
const empty = [];
for (const ch of viChars) {
  const g = glyphs.get(ch.codePointAt(0));
  if (!g) { missing.push(ch); continue; }
  if (inkCount(g) === 0) empty.push(ch);
}
console.log(`Vietnamese sample: ${viChars.length} unique characters; missing metrics: ${missing.length}; empty glyphs: ${empty.length}`);
if (missing.length) console.log('missing:', missing.join(''));
if (empty.length) console.log('empty:', empty.join(''));

let totalEmpty = 0;
for (const [id, g] of glyphs) if (g.w && g.h && inkCount(g) === 0) totalEmpty++;
console.log(`All ${glyphs.size} glyphs: ${totalEmpty} have metrics but no pixels.`);
if (missing.length || empty.length) process.exit(1);
