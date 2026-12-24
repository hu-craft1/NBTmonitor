// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what is on the head unit now, and its logs
const fs = require('node:fs/promises');
const { join, posix } = require('node:path');
const { at, FILES, FLAGS, LIBRARY, MANIFEST, LOGS, REMOVAL_ASKED } = require('./app');
const { UserError } = require('./errors');
const folder = require('./folder');

function describe({ there, manifest, library, flags, removing }) {
  if (removing && !manifest) return 'removing';
  if (!there || (!manifest && !library)) return 'none';
  if (!manifest || !library || !flags.armed) return flags.disabled ? 'blocked' : 'incomplete';
  if (flags.disabled) return 'blocked';
  if (flags.proven) return 'working';
  return flags.attempt ? 'trial' : 'waiting';
}

// current: whether the head unit has exactly the files of this build, or null when that cannot be said
async function status(unit, payload) {
  const removing = await unit.exists(REMOVAL_ASKED);
  const there = await folder.present(unit);
  const flags = {};
  for (const name of FLAGS) flags[name] = there && await unit.exists(at(name));
  const manifest = there && await unit.is('-f', at(MANIFEST));
  const library = there && await unit.is('-f', at(LIBRARY));
  let current = null;
  if (manifest && payload) {
    current = true;
    for (const name of FILES) current = current && await unit.holds(at(name), payload.files[name]);
  }
  return { state: describe({ there, manifest, library, flags, removing }), current, flags };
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
    throw new UserError('Unitatea nu are încă loguri. Deschide NBTmonitor în mașină și încearcă din nou.');
  }
  return saved;
}

module.exports = { status, saveLogs, describe };
