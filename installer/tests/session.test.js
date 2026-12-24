// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the whole way over a real SSH connection to a pretend head unit: connect, install, look, ask to remove
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const test = require('node:test');
const { Server, utils } = require('ssh2');
const jobs = require('../jobs');
const { findHeadUnit, speaksSsh } = require('../core/search');
const { fakeBuild, FakeUnit } = require('./helpers');

async function sshServer(context, fake) {
  const key = utils.generateKeyPairSync('rsa', { bits: 2048 });
  const server = new Server({ hostKeys: [key.private] }, client => {
    client.on('error', () => {});
    client.on('authentication', login =>
      (login.method === 'password' && login.password === 'secret' ? login.accept() : login.reject(['password'])));
    client.on('session', accept => accept().on('exec', (start, _refuse, { command }) => {
      const stream = start();
      const input = [];
      stream.on('data', chunk => input.push(chunk));
      stream.on('end', async () => {
        const result = await fake.run(command, { input: Buffer.concat(input) });
        stream.write(result.out);
        stream.stderr.write(result.err);
        stream.exit(result.code);
        stream.end();
      });
    }));
  });
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  context.after(() => server.close());
  return server.address().port;
}

test('connect, install, status and removal over SSH', async context => {
  const fake = await FakeUnit.create();
  const folder = join(fake.root, 'build');
  await fakeBuild(folder);
  const port = await sshServer(context, fake);
  const sent = [];
  const actions = jobs({ payloadFolder: folder, chooseFolder: async () => null,
    send: (channel, data) => sent.push([channel, data]), restartUnit: async () => fake.restart() });
  context.after(() => actions.disconnect());
  await assert.rejects(actions.status(), /Nu ești conectat/);
  await assert.rejects(actions.connect({ host: '127.0.0.1', port, password: 'wrong' }), /Parolă greșită/);
  const first = await actions.connect({ host: '127.0.0.1', port, password: 'secret' });
  assert.equal(first.status.state, 'none');
  const installed = await actions.install();
  assert.equal(installed.state, 'waiting');
  assert.equal(installed.current, true);
  assert.ok(sent.some(([channel, step]) => channel === 'progress' && step.done === step.total));
  assert.equal((await actions.remove()).outcome, 'restart');
  await actions.restart();
  const later = await actions.connect({ host: '127.0.0.1', port, password: 'secret' });
  assert.equal(later.removal, 'removed');
  assert.equal(later.status.state, 'none');
  assert.equal(await speaksSsh('127.0.0.1', port), true);
});

test('the head unit is looked for at the usual address first', async () => {
  const probe = async (host, port) => host === '169.254.199.99' && port === 31;
  assert.deepEqual(await findHeadUnit({ probe, heard: async () => [] }), { host: '169.254.199.99', port: 31 });
  assert.equal(await findHeadUnit({ probe: async () => false, heard: async () => ['169.254.7.7'] }), null);
});
