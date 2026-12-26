// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what is on the head unit now, and its logs
const fs = require('node:fs/promises');
const { join, posix } = require('node:path');
const { at, CYLINDERS, FILES, FLAGS, LIBRARY, MANIFEST, LOGS, REMOVAL_ASKED } = require('./app');
const { UserError } = require('./errors');
const folder = require('./folder');
const { filesFor } = require('./payload');

function describe({ there, manifest, library, flags, removing }) {
  if (removing && !manifest) return 'removing';
  if (!there || (!manifest && !library)) return 'none';
  if (!manifest || !library || !flags.armed) return flags.disabled ? 'blocked' : 'incomplete';
  if (flags.disabled) return 'blocked';
  if (flags.proven) return 'working';
  return flags.attempt ? 'trial' : 'waiting';
}

// current: whether the head unit has exactly the files of this build, or null when that cannot be said
// cylinders: what the head unit was set up for, null when it does not say
async function status(unit, payload) {
  const removing = await unit.exists(REMOVAL_ASKED);
  const there = await folder.present(unit);
  const flags = {};
  for (const name of FLAGS) flags[name] = there && await unit.exists(at(name));
  const manifest = there && await unit.is('-f', at(MANIFEST));
  const library = there && await unit.is('-f', at(LIBRARY));
  const kept = there ? await unit.text(at(CYLINDERS)) : null;
  const cylinders = kept === null ? null : kept.toString('latin1').startsWith('6') ? 6 : 4;
  let current = null;
  if (manifest && payload) {
    const files = filesFor(payload, cylinders);
    current = true;
    for (const name of FILES) current = current && await unit.holds(at(name), files[name]);
  }
  return { state: describe({ there, manifest, library, flags, removing }), current, cylinders, flags };
}

async function saveLogs(unit, target) {
  const saved = [];
  for (const path of LOGS) {
    const data = await unit.text(path);
    if (data === null) continue;
    await fs.mkdir(target, { recursive: true });
    const file = join(target, posix.basename(path));
    await fs.writeFile(file, data);
    saved.push(file);
  }
  if (!saved.length) {
    throw new UserError('The head unit has no logs yet. Open NBTmonitor in the car and try again.');
  }
  return saved;
}

module.exports = { status, saveLogs, describe };
