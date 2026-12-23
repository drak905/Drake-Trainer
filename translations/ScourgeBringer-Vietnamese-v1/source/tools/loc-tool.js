#!/usr/bin/env node
/*
 * ScourgeBringer localization catalog codec.
 *
 * The game stores each language as a gzip-compressed custom catalog:
 *   int32 version (currently 9)
 *   repeated sections:
 *     int32 sectionId
 *     int32 entryCount
 *     repeated entries:
 *       int32 id
 *       ULEB128 byteLength
 *       UTF-8 text
 *
 * Commands:
 *   node loc-tool.js decode <catalog> <out.json>
 *   node loc-tool.js encode <in.json> <out.catalog> [--gzip]
 *   node loc-tool.js stats  <catalog>
 */
'use strict';

const fs = require('fs');
const zlib = require('zlib');

function readUleb(buf, pos) {
  let value = 0;
  let shift = 0;
  for (;;) {
    if (pos >= buf.length) throw new Error('Unexpected end of ULEB128 value');
    const byte = buf[pos++];
    value |= (byte & 0x7f) << shift;
    if ((byte & 0x80) === 0) return [value >>> 0, pos];
    shift += 7;
    if (shift > 35) throw new Error('ULEB128 value is too large');
  }
}

function writeUleb(value) {
  const out = [];
  do {
    let byte = value & 0x7f;
    value >>>= 7;
    if (value) byte |= 0x80;
    out.push(byte);
  } while (value);
  return Buffer.from(out);
}

// Same gzip header as .NET GZipStream on Windows: XFL=4, OS=0.
function gzipDotNet(buf) {
  const deflated = zlib.deflateRawSync(buf, { level: 9 });
  const header = Buffer.from([0x1f, 0x8b, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00]);
  const trailer = Buffer.alloc(8);
  trailer.writeUInt32LE(zlib.crc32(buf) >>> 0, 0);
  trailer.writeUInt32LE(buf.length >>> 0, 4);
  return Buffer.concat([header, deflated, trailer]);
}

function decodeCatalog(raw) {
  const buf = raw[0] === 0x1f && raw[1] === 0x8b ? zlib.gunzipSync(raw) : raw;
  let pos = 0;
  const version = buf.readInt32LE(pos);
  pos += 4;
  const sections = [];
  while (pos < buf.length) {
    const id = buf.readInt32LE(pos);
    pos += 4;
    const count = buf.readInt32LE(pos);
    pos += 4;
    const entries = [];
    for (let i = 0; i < count; i++) {
      const entryId = buf.readInt32LE(pos);
      pos += 4;
      let length;
      [length, pos] = readUleb(buf, pos);
      const text = buf.toString('utf8', pos, pos + length);
      pos += length;
      entries.push({ id: entryId, text });
    }
    sections.push({ id, entries });
  }
  if (pos !== buf.length) throw new Error(`Trailing bytes: ${buf.length - pos}`);
  return { version, sections };
}

function encodeCatalog(doc) {
  const chunks = [];
  const i32 = Buffer.alloc(4);
  i32.writeInt32LE(doc.version);
  chunks.push(Buffer.from(i32));
  for (const section of doc.sections) {
    i32.writeInt32LE(section.id);
    chunks.push(Buffer.from(i32));
    i32.writeInt32LE(section.entries.length);
    chunks.push(Buffer.from(i32));
    for (const entry of section.entries) {
      i32.writeInt32LE(entry.id);
      chunks.push(Buffer.from(i32));
      const text = Buffer.from(entry.text, 'utf8');
      chunks.push(writeUleb(text.length), text);
    }
  }
  return Buffer.concat(chunks);
}

function main() {
  const [command, input, output, ...flags] = process.argv.slice(2);
  if (!command || !input) {
    console.error('Usage: loc-tool.js <decode|encode|stats> <input> [output] [--gzip]');
    process.exit(2);
  }
  if (command === 'decode') {
    const doc = decodeCatalog(fs.readFileSync(input));
    if (!output) throw new Error('decode needs an output JSON path');
    fs.writeFileSync(output, JSON.stringify(doc, null, 2) + '\n', 'utf8');
    console.log(`Decoded ${input} -> ${output}`);
  } else if (command === 'encode') {
    const doc = JSON.parse(fs.readFileSync(input, 'utf8'));
    if (!output) throw new Error('encode needs an output catalog path');
    let buf = encodeCatalog(doc);
    if (flags.includes('--gzip')) buf = gzipDotNet(buf);
    fs.writeFileSync(output, buf);
    console.log(`Encoded ${input} -> ${output} (${buf.length} bytes)`);
  } else if (command === 'stats') {
    const doc = decodeCatalog(fs.readFileSync(input));
    const total = doc.sections.reduce((n, s) => n + s.entries.length, 0);
    console.log(`version=${doc.version} sections=${doc.sections.length} entries=${total}`);
    for (const s of doc.sections) console.log(`  section ${s.id}: ${s.entries.length}`);
  } else {
    throw new Error(`Unknown command: ${command}`);
  }
}

module.exports = { decodeCatalog, encodeCatalog, readUleb, writeUleb, gzipDotNet };

if (require.main === module) {
  try {
    main();
  } catch (error) {
    console.error(error.stack || error.message);
    process.exit(1);
  }
}
