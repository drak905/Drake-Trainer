#!/usr/bin/env node
'use strict';
/*
 * Build the portable ScourgeBringer Vietnamese patch payload from the section
 * translations and the patched atlases, refresh the source copies, then write
 * patch.json and SHA256SUMS.txt.
 */
const fs = require('fs');
const path = require('path');
const zlib = require('zlib');
const crypto = require('crypto');
const { encodeCatalog } = require('./loc-tool');
const xnb = require('./xnb');

const root = 'D:/Developer/ScourgeBringer-Vietnamese';
const pkg = path.join(root, 'dist/ScourgeBringer-Vietnamese-v1');
const en = JSON.parse(fs.readFileSync(path.join(root, 'work/json/EN.json'), 'utf8'));

function sha256(buf) {
  return crypto.createHash('sha256').update(buf).digest('hex').toUpperCase();
}
function sha256File(file) {
  return sha256(fs.readFileSync(file));
}

// Match the gzip header emitted by .NET GZipStream on Windows (XFL=4, OS=0).
function gzipDotNet(buf) {
  const deflated = zlib.deflateRawSync(buf, { level: 9 });
  const header = Buffer.from([0x1f, 0x8b, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00]);
  const trailer = Buffer.alloc(8);
  trailer.writeUInt32LE(zlib.crc32(buf) >>> 0, 0);
  trailer.writeUInt32LE(buf.length >>> 0, 4);
  return Buffer.concat([header, deflated, trailer]);
}

let translated = 0;
for (const section of en.sections) {
  const file = path.join(root, `work/translations/section-${section.id}.json`);
  if (!fs.existsSync(file)) throw new Error(`Missing translation file: ${file}`);
  const doc = JSON.parse(fs.readFileSync(file, 'utf8'));
  const map = doc.translations || {};
  for (const entry of section.entries) {
    const value = map[String(entry.id)];
    if (typeof value !== 'string') throw new Error(`Missing ${section.id}:${entry.id} in ${file}`);
    entry.text = value;
    translated++;
  }
}

// The game shows this pair in Settings > Language. Keep it explicit.
en.sections[1].entries[0].text = 'Ngôn ngữ';
en.sections[1].entries[1].text = 'Tiếng Việt';

const raw = encodeCatalog(en);
const gz = gzipDotNet(raw);
const payloadDir = path.join(pkg, 'payload');
const sourceDir = path.join(pkg, 'source');
fs.mkdirSync(payloadDir, { recursive: true });
fs.mkdirSync(sourceDir, { recursive: true });
fs.writeFileSync(path.join(payloadDir, 'IT'), gz);
fs.writeFileSync(path.join(root, 'work/json/VI.json'), JSON.stringify(en, null, 2) + '\n', 'utf8');

// Patched atlases, all verified as real XNB files with the expected sizes.
const atlases = [
  { key: 'common2', file: 'common_2.xnb', dims: [2048, 2048], vanillaFile: 'work/real-common_2.original.xnb' },
  { key: 'common3', file: 'common_3.xnb', dims: [2048, 2048], vanillaFile: 'work/real-common_3.original.xnb' },
  { key: 'feedback', file: 'feedback.xnb', dims: [256, 64], vanillaFile: 'work/real-feedback.original.xnb' },
];
const atlasHashes = {};
for (const a of atlases) {
  const src = path.join(root, 'work', `${a.key === 'common2' ? 'common_2' : a.key === 'common3' ? 'common_3' : 'feedback'}-vi.xnb`);
  const vanilla = path.join(root, a.vanillaFile);
  if (!fs.existsSync(src)) throw new Error(`Missing patched atlas: ${src}`);
  if (!fs.existsSync(vanilla)) throw new Error(`Missing original atlas: ${vanilla}`);
  const info = xnb.decode(src);
  if (info.width !== a.dims[0] || info.height !== a.dims[1]) {
    throw new Error(`${src}: unexpected texture size ${info.width}x${info.height}`);
  }
  fs.copyFileSync(src, path.join(payloadDir, a.file));
  atlasHashes[a.key] = {
    vanilla: sha256File(vanilla),
    patched: sha256File(src),
  };
}

// Refresh the reproducible source copies kept inside the package.
const sourceFiles = [
  ['work/json/EN.json', 'EN.json'],
  ['work/json/VI.json', 'VI.json'],
  ['work/baked-menu-vi.json', 'baked-menu-vi.json'],
  ['work/controls-vi.json', 'controls-vi.json'],
  ['work/feedback-vi.json', 'feedback-vi.json'],
  ['work/TRANSLATION_GUIDE.md', 'TRANSLATION_GUIDE.md'],
];
for (const [from, to] of sourceFiles) {
  const src = path.join(root, from);
  if (!fs.existsSync(src)) throw new Error(`Missing source file: ${src}`);
  fs.copyFileSync(src, path.join(sourceDir, to));
}
const sourceTools = [
  'bmfont-render.js', 'build-package.js', 'check-font.js', 'loc-tool.js',
  'patch-menu-atlas.js', 'patch-controls-atlas.js', 'patch-feedback-atlas.js',
  'pixel-font.js', 'render-gdi-words.ps1', 'validate-translation.js', 'xnb.js',
];
const sourceToolsDir = path.join(sourceDir, 'tools');
fs.mkdirSync(sourceToolsDir, { recursive: true });
for (const name of sourceTools) {
  const src = path.join(root, 'tools', name);
  if (!fs.existsSync(src)) throw new Error(`Missing tool: ${src}`);
  fs.copyFileSync(src, path.join(sourceToolsDir, name));
}

const meta = {
  name: 'ScourgeBringer Vietnamese',
  version: 1,
  slot: 'IT',
  slot_note: 'The game has a fixed language list; Vietnamese replaces the Italian catalog and is labelled "Tieng Viet" in-game.',
  entry_count: translated,
  sections: en.sections.length,
  catalog_sha256: sha256(raw),
  vanilla_sha256: '7CBF807CFB9719E42EF25B6252CF79C347A4DD24E5C3F22B523E89D8CA085F43',
  patched_sha256: sha256(gz),
  built_at: new Date().toISOString(),
};
for (const a of atlases) {
  meta[`${a.key}_vanilla_sha256`] = atlasHashes[a.key].vanilla;
  meta[`${a.key}_patched_sha256`] = atlasHashes[a.key].patched;
}
fs.writeFileSync(path.join(pkg, 'patch.json'), JSON.stringify(meta, null, 2) + '\n', 'utf8');

// Recursive SHA256SUMS.txt over the package (everything except the checksum file itself).
function walk(dir, prefix, out) {
  for (const name of fs.readdirSync(dir).sort()) {
    const full = path.join(dir, name);
    const rel = prefix ? `${prefix}/${name}` : name;
    const st = fs.statSync(full);
    if (st.isDirectory()) walk(full, rel, out);
    else if (rel !== 'SHA256SUMS.txt') out.push([rel, sha256File(full)]);
  }
}
const entries = [];
walk(pkg, '', entries);
fs.writeFileSync(path.join(pkg, 'SHA256SUMS.txt'),
  entries.map(([name, hash]) => `${hash}  ${name}`).join('\n') + '\n', 'utf8');

console.log(`Built payload/IT: ${gz.length} bytes, ${translated} entries, sha256 ${meta.patched_sha256}`);
for (const a of atlases) {
  console.log(`payload/${a.file}: sha256 ${atlasHashes[a.key].patched} (vanilla ${atlasHashes[a.key].vanilla})`);
}
console.log(`SHA256SUMS.txt: ${entries.length} files`);
