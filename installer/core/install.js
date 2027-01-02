// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// installing and removing NBTmonitor, in an order that leaves a cut connection harmless
const { FOLDER, at, FILES, PACKS, PROGRAMS, MANIFEST, FRAMEWORK, FRAMEWORK_FOLDER, REMOVAL_ASKED,
  REMOVAL_WAITS, LANGUAGE, CAR, PLATE, FILTER, XDRIVE, XDRIVE_PROGRAMS, UNINSTALL } = require('./app');
const { symbolsOf } = require('./elf');
const { UserError } = require('./errors');
const folder = require('./folder');
const { filesFor } = require('./payload');
const { checked, read } = require('./stamp');
const { checkCar } = require('./xdrive');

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

// what is not asked for, the head unit keeps: language, car, number (null is none), whether there is a filter and
// whether it has the xDrive switch
async function install(unit, payload, report = () => {}, cylinders = 4, language = undefined, car = undefined,
  plate = undefined, fitted = undefined, oil = 'sensor', xdrive = undefined) {
  report('Checking the iDrive version', 0, FILES.length + 3);
  await checkFramework(unit, payload.needs);
  const switching = xdrive ?? (await folder.present(unit) && await folder.chosen(unit, XDRIVE) === '1');
  if (switching) {
    report('Checking that the car takes the xDrive switch', 0, FILES.length + 3);
    await checkCar(unit, payload.files[XDRIVE_PROGRAMS[0]]);
  }
  const names = switching ? [...XDRIVE_PROGRAMS, ...FILES] : FILES;
  const steps = names.length + 3;
  if (!await folder.present(unit)) await unit.run(`mkdir -p '${FOLDER}'`);
  await folder.regularFiles(unit);
  // without these two iDrive leaves the folder alone, so a copy cut short is never loaded
  await unit.remove(at('armed'));
  await unit.remove(at(MANIFEST));
  await unit.run(`chmod 0755 '${FOLDER}'`);
  const files = filesFor(payload, cylinders, language ?? await folder.chosen(unit, LANGUAGE),
    car ?? await folder.chosen(unit, CAR), plate === undefined ? read(await unit.text(at(PLATE))) : checked(plate),
    fitted ?? (await folder.chosen(unit, FILTER) !== '0'), oil, switching);
  for (const name of PACKS) await unit.remove(at(name));
  if (!switching) for (const name of XDRIVE_PROGRAMS) await unit.remove(at(name));
  for (const [index, name] of names.entries()) {
    report('Copying ' + name, index + 1, steps);
    await unit.write(at(name), files[name], PROGRAMS.includes(name) ? '0755' : '0644');
  }
  report('Activating', names.length + 1, steps);
  // a new library proves itself again from the next start, and an uninstall asked for in the car is off
  const marks = ['proven', 'displayed', 'active', 'disabled', 'attempt', 'restarted', 'restarted-before'];
  for (const name of [...marks, UNINSTALL]) {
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
