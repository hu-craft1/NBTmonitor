// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the app's folder on the head unit: whether it is there, what may be in it and how it is emptied
const { FOLDER, at, EVERY_FILE, MANIFEST } = require('./app');
const { UserError } = require('./errors');

async function present(unit) {
  if (await unit.is('-L', FOLDER)) throw new UserError('Folderul aplicației este o legătură. Nu ating nimic.');
  if (!await unit.exists(FOLDER)) return false;
  if (!await unit.is('-d', FOLDER)) throw new UserError('În locul folderului aplicației este un fișier.');
  return true;
}

// writing through a link would change a file somewhere else
async function regularFiles(unit) {
  for (const name of EVERY_FILE) {
    const path = at(name);
    if (await unit.is('-L', path) || (await unit.exists(path) && !await unit.is('-f', path))) {
      throw new UserError('Pe unitate există ceva neobișnuit: ' + path + '. Nu ating nimic.');
    }
  }
}

async function empty(unit) {
  if (!await present(unit)) return;
  await regularFiles(unit);
  await unit.remove(at('armed'));
  await unit.remove(at(MANIFEST));
  for (const name of EVERY_FILE) if (name !== 'armed' && name !== MANIFEST) await unit.remove(at(name));
  const listing = await unit.run(`ls -a '${FOLDER}'`);
  const others = listing.toString('latin1').split(/\r?\n/).filter(name => name && name !== '.' && name !== '..');
  if (others.length) throw new UserError('În folder au rămas fișiere pe care nu le cunosc: ' + others.join(', '));
  await unit.run(`rm -r '${FOLDER}'`);
}

module.exports = { present, regularFiles, empty };
