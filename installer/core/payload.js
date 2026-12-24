// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the files of one build, checked against the list the build wrote next to them
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { FILES, LIBRARY } = require('./app');
const { symbolsOf } = require('./elf');
const { UserError } = require('./errors');

const SYMBOLS = 'symbols.txt';
const BUILD_IT = 'Rulează întâi: python tools/build/build.py';

async function read(folder, name) {
  try {
    return await fs.readFile(join(folder, name));
  } catch {
    throw new UserError('Lipsește din build fișierul ' + name + '. ' + BUILD_IT);
  }
}

// symbols.txt has a line "library symbol" for every name the page library needs
function neededFrom(text) {
  const rows = text.toString('latin1').split(/\r?\n/).filter(Boolean).map(line => line.trim().split(/\s+/));
  return new Map(rows.map(([library, symbol]) => [symbol, library]));
}

async function loadPayload(folder) {
  let list;
  try {
    list = JSON.parse((await read(folder, 'payload.json')).toString('utf8'));
  } catch (error) {
    if (error instanceof UserError) throw error;
    throw new UserError('Lista build-ului este stricată. ' + BUILD_IT);
  }
  const files = {};
  for (const name of [...FILES, SYMBOLS]) {
    files[name] = await read(folder, name);
    if (createHash('sha256').update(files[name]).digest('hex') !== list.files?.[name]) {
      throw new UserError('Fișierul ' + name + ' nu este cel din build. ' + BUILD_IT);
    }
  }
  const needs = neededFrom(files[SYMBOLS]);
  delete files[SYMBOLS];
  const library = symbolsOf(files[LIBRARY]);
  if (!library.offers.has('pluginAppInfo') || library.needs.size !== needs.size ||
      [...library.needs].some(name => !needs.has(name))) {
    throw new UserError('Biblioteca paginii nu se potrivește cu lista ei de simboluri. ' + BUILD_IT);
  }
  return { files, needs, version: list.version, built: list.built };
}

module.exports = { loadPayload };
