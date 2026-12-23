'use strict';
const fs = require('fs');
const path = require('path');
const lz4 = require('D:/Developer/ScourgeBringer-Vietnamese/work/npmtest/node_modules/lz4js');

function read7(buf, pos) {
  let value = 0, shift = 0;
  for (;;) {
    const b = buf[pos++];
    value |= (b & 0x7f) << shift;
    if (!(b & 0x80)) return [value, pos];
    shift += 7;
  }
}

function decode(file) {
  const raw = fs.readFileSync(file);
  if (raw.toString('ascii', 0, 3) !== 'XNB') throw new Error('Not an XNB file: ' + file);
  const compressed = (raw[5] & 0x40) !== 0 || (raw[5] & 0x80) !== 0;
  let payload;
  if (compressed) {
    const size = raw.readUInt32LE(10);
    payload = Buffer.alloc(size);
    lz4.decompressBlock(raw.subarray(14), payload, 0, raw.length - 14, 0);
  } else {
    payload = Buffer.from(raw.subarray(10));
  }
  let pos = 0;
  let readerCount;
  [readerCount, pos] = read7(payload, pos);
  const readers = [];
  for (let i = 0; i < readerCount; i++) {
    let len;
    [len, pos] = read7(payload, pos);
    readers.push(payload.toString('utf8', pos, pos + len));
    pos += len;
    pos += 4;
  }
  let sharedCount;
  [sharedCount, pos] = read7(payload, pos);
  const surfaceFormat = payload.readInt32LE(pos); pos += 4;
  const flagByte = payload[pos]; pos += 1;
  const width = payload.readInt32LE(pos); pos += 4;
  const height = payload.readInt32LE(pos); pos += 4;
  const mipCount = payload.readInt32LE(pos); pos += 4;
  const dataSize = payload.readInt32LE(pos); pos += 4;
  const dataOffset = pos;
  if (dataSize !== width * height * 4) throw new Error(`Unsupported texture data ${dataSize} for ${width}x${height}`);
  return {
    raw, compressed, payload, readers, sharedCount, surfaceFormat, flagByte,
    width, height, mipCount, dataSize, dataOffset,
    data: Buffer.from(payload.subarray(dataOffset, dataOffset + dataSize)),
  };
}

function encode(info, newData) {
  if (newData.length !== info.dataSize) throw new Error('Texture data size changed');
  const payload = Buffer.from(info.payload);
  newData.copy(payload, info.dataOffset);
  const compressed = Buffer.alloc(lz4.compressBound(payload.length));
  const size = lz4.compressBlock(payload, compressed, 0, payload.length, new Uint32Array(1 << 16));
  if (!size) throw new Error('LZ4 compression failed');
  const header = Buffer.from(info.raw.subarray(0, 10));
  header.writeUInt32LE(10 + 4 + size, 6);
  const sizeBuf = Buffer.alloc(4);
  sizeBuf.writeUInt32LE(payload.length);
  return Buffer.concat([header, sizeBuf, compressed.subarray(0, size)]);
}

module.exports = { decode, encode };
