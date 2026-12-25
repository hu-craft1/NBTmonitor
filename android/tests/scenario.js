// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// one life of an installation: wrong password, install, logs, restart, uninstall
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { at, PAGE_LOG, FOLDER } = require('../../installer/core/app');

async function listing(folder) {
  const names = await fs.readdir(folder).catch(() => []);
  const rows = await Promise.all(names.sort().map(async name => {
    const { mode, size } = await fs.stat(join(folder, name));
    return `${name} ${(mode & 0o777).toString(8)} ${size}`;
  }));
  return rows.join(', ');
}

async function scenario(program, unit, gateway) {
  const { fake, port } = unit;
  const seen = [];
  const step = async (name, request, input) => {
    fake.commands.length = 0;
    program.events.length = 0;
    const start = Date.now();
    const answer = await program.ask(request, input);
    if (process.env.NBT_TIMES) console.error(name, Date.now() - start, 'ms');
    // no value is no value, whether it comes as null or not at all
    if (answer.value === null || answer.value === undefined) delete answer.value;
    // the folder for the logs has its own place in each run
    if (answer.value && request === 'logs') answer.value = await listing(program.logs);
    seen.push({ name, answer, commands: [...fake.commands], events: [...program.events],
      folder: await listing(fake.path(FOLDER)) });
    return answer;
  };
  const login = { host: '127.0.0.1', port, password: 'secret' };
  await step('wrong password', 'connect', { ...login, password: 'no' });
  assert.equal((await step('connect', 'connect', login)).value.status.state, 'none');
  assert.equal((await step('install', 'install')).value.state, 'waiting');
  assert.equal((await step('status', 'status')).value.current, true);
  await fs.writeFile(fake.path(at('attempt')), '1\n');
  await fs.writeFile(fake.path(PAGE_LOG), 'load: attempt recorded\n');
  await step('logs', 'logs');
  await step('restart', 'restart');
  seen.push({ name: 'what the gateway heard', heard: [...gateway.heard] });
  await step('connect again', 'connect', login);
  assert.equal((await step('uninstall', 'remove')).value.outcome, 'restart');
  await step('still waiting', 'connect', login);
  await fake.restart();
  assert.equal((await step('removed', 'connect', login)).value.removal, 'removed');
  return seen;
}

module.exports = { scenario };
