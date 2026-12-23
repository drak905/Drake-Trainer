#!/usr/bin/env node
'use strict';
/*
 * Validate the Vietnamese section translations against the English source.
 * Usage: node validate-translation.js [--allow-identical]
 */
const fs = require('fs');
const path = require('path');

const root = 'D:/Developer/ScourgeBringer-Vietnamese';
const en = JSON.parse(fs.readFileSync(path.join(root, 'work/json/EN.json'), 'utf8'));
const fontPath = 'D:/EpicGames/Scourgebringer/Content/Fonts/highdef.fnt';
const allowIdentical = process.argv.includes('--allow-identical');
const problems = [];
const warnings = [];
const merged = new Map();

function charIdsFromBmf(file) {
  const b = fs.readFileSync(file);
  if (b.toString('ascii', 0, 3) !== 'BMF') throw new Error('Not a BMFont file: ' + file);
  let p = 4;
  const ids = new Set();
  while (p < b.length) {
    const type = b[p++];
    const size = b.readUInt32LE(p); p += 4;
    const end = p + size;
    if (type === 4) {
      for (let q = p; q < end; q += 20) ids.add(b.readUInt32LE(q));
    }
    p = end;
  }
  return ids;
}

const fontIds = charIdsFromBmf(fontPath);

for (const section of en.sections) {
  const file = path.join(root, `work/translations/section-${section.id}.json`);
  if (!fs.existsSync(file)) {
    problems.push(`Missing translation file: ${file}`);
    continue;
  }
  let doc;
  try {
    doc = JSON.parse(fs.readFileSync(file, 'utf8'));
  } catch (e) {
    problems.push(`Invalid JSON in ${file}: ${e.message}`);
    continue;
  }
  if (doc.section !== section.id) problems.push(`${file}: section is ${doc.section}, expected ${section.id}`);
  const t = doc.translations || {};
  for (const entry of section.entries) {
    const key = String(entry.id);
    if (!(key in t)) { problems.push(`${section.id}:${entry.id}: missing translation`); continue; }
    const vi = t[key];
    merged.set(`${section.id}:${entry.id}`, vi);
    if (typeof vi !== 'string') { problems.push(`${section.id}:${entry.id}: translation is not a string`); continue; }
    if (vi.normalize('NFC') !== vi) problems.push(`${section.id}:${entry.id}: not NFC-normalized`);
    const srcNl = (entry.text.match(/\n/g) || []).length;
    const viNl = (vi.match(/\n/g) || []).length;
    if (srcNl !== viNl) problems.push(`${section.id}:${entry.id}: newline count ${viNl}, expected ${srcNl}`);
    const srcNums = (entry.text.match(/\d+(?:\.\d+)?/g) || []).sort();
    const viNums = (vi.match(/\d+(?:\.\d+)?/g) || []).sort();
    if (srcNums.join('|') !== viNums.join('|')) {
      problems.push(`${section.id}:${entry.id}: numbers [${viNums}] do not match source [${srcNums}]`);
    }
    if (entry.text.includes('<3') && !vi.includes('<3')) problems.push(`${section.id}:${entry.id}: lost <3`);
    if (entry.text === 'MISSING_STRING' && vi !== 'MISSING_STRING') problems.push(`${section.id}:${entry.id}: MISSING_STRING was changed`);
    if (!allowIdentical && entry.text === vi && entry.text.length > 3 && !/^(BLAST\.32|MISSING_STRING|[A-Z0-9 .:'-]+)$/.test(entry.text)) {
      warnings.push(`${section.id}:${entry.id}: unchanged: ${JSON.stringify(entry.text.slice(0, 60))}`);
    }
    for (const ch of vi) {
      const cp = ch.codePointAt(0);
      if (cp > 0x7f && !fontIds.has(cp)) problems.push(`${section.id}:${entry.id}: U+${cp.toString(16).toUpperCase()} is not in highdef.fnt`);
    }
  }
}

const total = en.sections.reduce((n, s) => n + s.entries.length, 0);
console.log(`merged ${merged.size}/${total} entries`);
if (warnings.length) {
  console.log(`\nWARNINGS (${warnings.length}):`);
  for (const w of warnings) console.log('  ' + w);
}
if (problems.length) {
  console.log(`\nPROBLEMS (${problems.length}):`);
  for (const p of problems) console.log('  ' + p);
  process.exit(1);
}
console.log('\nAll checks passed.');
