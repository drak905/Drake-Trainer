#!/usr/bin/env node
'use strict';
const fs = require('fs');
const path = require('path');
const { PNG } = require('D:/Developer/ScourgeBringer-Vietnamese/work/npmtest/node_modules/pngjs');

function lz4BlockDecompress(src, expectedSize) {
  const dst = Buffer.alloc(expectedSize);
  let sp = 0, dp = 0;
  while (sp < src.length) {
    const token = src[sp++];
    let literals = token >>> 4;
    if (literals === 15) { let b; do { b = src[sp++]; literals += b; } while (b === 255); }
    src.copy(dst, dp, sp, sp + literals); sp += literals; dp += literals;
    if (sp >= src.length) break;
    const offset = src[sp] | (src[sp + 1] << 8); sp += 2;
    let match = (token & 0x0f) + 4;
    if ((token & 0x0f) === 15) { let b; do { b = src[sp++]; match += b; } while (b === 255); }
    let mp = dp - offset;
    for (let i = 0; i < match; i++) dst[dp++] = dst[mp++];
  }
  return dst;
}
function read7(buf, pos) {
  let value = 0, shift = 0;
  for (;;) { const b = buf[pos++]; value |= (b & 0x7f) << shift; if (!(b & 0x80)) return [value, pos]; shift += 7; }
}
function decodeXnb(file) {
  const b = fs.readFileSync(file);
  if (b.toString('ascii', 0, 3) !== 'XNB') throw new Error('not xnb');
  const compressed = (b[5] & 0x40) || (b[5] & 0x80);
  const payload = compressed ? lz4BlockDecompress(b.subarray(14), b.readUInt32LE(10)) : b.subarray(10);
  let pos = 0;
  let count; [count, pos] = read7(payload, pos);
  const readers = [];
  for (let i = 0; i < count; i++) {
    let len; [len, pos] = read7(payload, pos);
    readers.push(payload.toString('utf8', pos, pos + len)); pos += len;
    pos += 4;
  }
  let shared; [shared, pos] = read7(payload, pos);
  const surfaceFormat = payload.readInt32LE(pos); pos += 4;
  pos += 1;
  const width = payload.readInt32LE(pos); pos += 4;
  const height = payload.readInt32LE(pos); pos += 4;
  const mipCount = payload.readInt32LE(pos); pos += 4;
  const dataSize = payload.readInt32LE(pos); pos += 4;
  if (dataSize !== width * height * 4) throw new Error(`unexpected data size ${dataSize} for ${width}x${height}`);
  return { readers, surfaceFormat, width, height, mipCount, data: payload.subarray(pos, pos + dataSize) };
}
const content = 'D:/EpicGames/Scourgebringer/Content';
const outDir = 'D:/Developer/ScourgeBringer-Vietnamese/work/textures';
fs.mkdirSync(outDir, { recursive: true });
const files = fs.readdirSync(content).filter(f => /^common_\d+\.xnb$/.test(f) || f === 'feedback.xnb');
for (const file of files) {
  const t = decodeXnb(path.join(content, file));
  const png = new PNG({ width: t.width, height: t.height });
  t.data.copy(png.data);
  const out = path.join(outDir, file.replace('.xnb', '.png'));
  fs.writeFileSync(out, PNG.sync.write(png));
  console.log(`${file} ${t.width}x${t.height} readers=${t.readers.join(',')} -> ${out}`);
}
