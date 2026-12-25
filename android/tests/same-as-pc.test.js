// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the phone and the pc installer are given the same requests: the head unit has to see the same commands
const assert = require('node:assert/strict');
const { spawn } = require('node:child_process');
const fs = require('node:fs/promises');
const { join, delimiter } = require('node:path');
const readline = require('node:readline');
const test = require('node:test');
const jobs = require('../../installer/jobs');
const { restart, sendReset } = require('../../installer/core/restart');
const { startUnit, startGateway } = require('./unit-server');
const { scenario } = require('./scenario');

const PAYLOAD = join(__dirname, '..', '..', 'build', 'payload');
const JARS = process.env.NBT_JARS || join(__dirname, 'libs');

async function pc(unit, gateway) {
  const events = [];
  const logs = join(unit.fake.root, 'logs');
  const actions = jobs({ payloadFolder: PAYLOAD, chooseFolder: async () => logs,
    send: (name, data) => name === 'progress' && events.push(data),
    restartUnit: (link, local) => restart(link, local, { find: async () => ['127.0.0.1'],
      send: (to, options) => sendReset(to, { ...options, port: gateway.port }) }) });
  const ask = async (name, input) => {
    try {
      return { value: await actions[name](input) };
    } catch (error) {
      return { error: error.message };
    }
  };
  return { ask, events, logs, end: () => actions.disconnect() };
}

async function phone(unit, gateway, classes) {
  const events = [];
  const logs = join(unit.fake.root, 'logs');
  const path = [classes, join(JARS, 'jsch.jar'), join(JARS, 'json.jar')].join(delimiter);
  const child = spawn('java', ['-cp', path, 'Runner', PAYLOAD, logs, String(gateway.port)],
    { stdio: ['pipe', 'pipe', 'inherit'] });
  const waiting = [];
  readline.createInterface({ input: child.stdout }).on('line', line => {
    const data = JSON.parse(line.slice(2));
    if (line[0] === 'E') events.push(data);
    else waiting.shift()(data);
  });
  const ask = (name, input) => new Promise(resolve => {
    waiting.push(resolve);
    child.stdin.write(JSON.stringify({ name, input }) + '\n');
  });
  return { ask, events, logs, end: () => child.stdin.end() };
}

test('the phone does on the head unit what the pc installer does', { timeout: 120000 }, async () => {
  const classes = await fs.mkdtemp(join(require('node:os').tmpdir(), 'classes-'));
  const sources = join(__dirname, '..', 'app', 'src', 'main', 'java', 'ro', 'hucraft', 'nbtmonitor', 'core');
  const files = (await fs.readdir(sources)).map(name => join(sources, name));
  const path = [join(JARS, 'jsch.jar'), join(JARS, 'json.jar')].join(delimiter);
  require('node:child_process').execFileSync('javac', ['--release', '17', '-cp', path, '-d', classes,
    ...files, join(__dirname, 'Runner.java')]);
  const results = [];
  for (const start of [pc, unit => unit]) {
    const unit = await startUnit(PAYLOAD);
    const gateway = await startGateway();
    const program = start === pc ? await pc(unit, gateway) : await phone(unit, gateway, classes);
    results.push(await scenario(program, unit, gateway));
    program.end();
    unit.close();
    gateway.close();
  }
  const [expected, got] = results;
  assert.equal(got.length, expected.length);
  for (const [index, step] of expected.entries()) assert.deepEqual(got[index], step, step.name);
});
