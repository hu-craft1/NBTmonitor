// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the names a 32-bit x86 library offers and the names it needs, from its dynamic symbol table

const SHT_DYNSYM = 11;

function sectionsOf(data) {
  if (data.length < 52 || data.toString('latin1', 0, 6) !== '\x7fELF\x01\x01') throw new Error('not a 32-bit ELF file');
  const table = data.readUInt32LE(32);
  const size = data.readUInt16LE(46);
  const count = data.readUInt16LE(48);
  if (!table || size !== 40 || table + count * size > data.length) throw new Error('no section table');
  return Array.from({ length: count }, (_, index) => {
    const head = table + index * size;
    const [type, offset, length, link] = [4, 16, 20, 24].map(field => data.readUInt32LE(head + field));
    return { type, offset, length, link };
  });
}

function symbolsOf(data) {
  const sections = sectionsOf(data);
  const symbols = sections.find(section => section.type === SHT_DYNSYM);
  const strings = symbols && sections[symbols.link];
  if (!strings || symbols.offset + symbols.length > data.length || strings.offset + strings.length > data.length) {
    throw new Error('no dynamic symbols');
  }
  const names = data.subarray(strings.offset, strings.offset + strings.length);
  const needs = new Set();
  const offers = new Set();
  for (let entry = symbols.offset; entry + 16 <= symbols.offset + symbols.length; entry += 16) {
    const start = data.readUInt32LE(entry);
    const binding = data[entry + 12] >> 4;
    // only global and weak names take part in linking
    if (!start || (binding !== 1 && binding !== 2)) continue;
    const name = names.toString('latin1', start, names.indexOf(0, start));
    const hidden = data[entry + 13] & 3;
    if (data.readUInt16LE(entry + 14) === 0) needs.add(name);
    else if (hidden === 0 || hidden === 3) offers.add(name);
  }
  return { needs, offers };
}

module.exports = { symbolsOf };
