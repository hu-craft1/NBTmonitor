// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// installing and removing NBTmonitor, in an order that leaves a cut connection harmless
const { FOLDER, at, FILES, PROGRAMS, MANIFEST, FRAMEWORK, FRAMEWORK_FOLDER, REMOVAL_ASKED,
  REMOVAL_WAITS } = require('./app');
const { symbolsOf } = require('./elf');
const { UserError } = require('./errors');
const folder = require('./folder');
const { filesFor } = require('./payload');

// every name the page library takes from iDrive has to be in this head unit's libraries
async function checkFramework(unit, needs) {
  const offered = new Set();
  for (const name of FRAMEWORK) {
    for (const symbol of symbolsOf(await unit.fetch(FRAMEWORK_FOLDER + name)).offers) offered.add(symbol);
  }
  const missing = [...needs].filter(([symbol, library]) => FRAMEWORK.includes(library) && !offered.has(symbol));
  if (missing.length) {
    throw new UserError(`The iDrive version on the head unit does not match (missing functions: ${missing.length}). ` +
      'Nothing was copied.');
  }
}

async function install(unit, payload, report = () => {}, cylinders = 4) {
  const steps = FILES.length + 3;
  report('Checking the iDrive version', 0, steps);
  await checkFramework(unit, payload.needs);
  if (!await folder.present(unit)) await unit.run(`mkdir -p '${FOLDER}'`);
  await folder.regularFiles(unit);
  // without these two iDrive leaves the folder alone, so a copy cut short is never loaded
  await unit.remove(at('armed'));
  await unit.remove(at(MANIFEST));
  await unit.run(`chmod 0755 '${FOLDER}'`);
  const files = filesFor(payload, cylinders);
  for (const [index, name] of FILES.entries()) {
    report('Copying ' + name, index + 1, steps);
    await unit.write(at(name), files[name], PROGRAMS.includes(name) ? '0755' : '0644');
  }
  report('Activating', FILES.length + 1, steps);
  // a new library proves itself again from the next start
  for (const name of ['proven', 'displayed', 'active', 'disabled', 'attempt']) {
    await unit.remove(at(name));
    await unit.remove(at(name + '.tmp'));
  }
  await unit.write(at('armed'), Buffer.from('1\n'), '0644');
  await unit.remove(REMOVAL_ASKED);
  await unit.remove(REMOVAL_WAITS);
  report('Done', steps, steps);
}

// the library may be loaded now: it is switched off here and deleted after a restart
async function askRemoval(unit) {
  if (!await folder.present(unit)) return 'none';
  await folder.regularFiles(unit);
  await unit.touch(REMOVAL_WAITS);
  await unit.touch(REMOVAL_ASKED);
  await unit.remove(at('armed'));
  await unit.remove(at(MANIFEST));
  return 'restart';
}

// called after a connection is made: nothing, 'restart' while it still waits, or 'removed'
async function finishRemoval(unit) {
  if (!await unit.exists(REMOVAL_ASKED)) return null;
  const installedAgain = await unit.exists(at(MANIFEST));
  if (!installedAgain && await unit.exists(REMOVAL_WAITS)) return 'restart';
  if (!installedAgain) await folder.empty(unit);
  await unit.remove(REMOVAL_ASKED);
  await unit.remove(REMOVAL_WAITS);
  return installedAgain ? null : 'removed';
}

module.exports = { install, askRemoval, finishRemoval };
