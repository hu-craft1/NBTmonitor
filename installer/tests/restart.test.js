// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the reset through a pretend gateway, and the mark of a first start around it
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const net = require('node:net');
const test = require('node:test');
const { at, FOLDER, PAGE_LOG } = require('../core/app');
const { restart, sendReset, frame } = require('../core/restart');
const { Unit } = require('../core/unit');
const { FakeUnit } = require('./helpers');

// answers the first request with the given frames, one after the other
async function gateway(context, ...answers) {
  const heard = [];
  const server = net.createServer(socket => socket.on('data', data => {
    heard.push(data.toString('hex'));
    const reply = answers.shift();
    if (reply) socket.write(reply);
  }));
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  context.after(() => server.close());
  return { port: server.address().port, heard };
}
const unitSays = (...bytes) => frame(1, [0x63, 0xF4, ...bytes]);

test('the reset is the diagnostic hard reset, after the echo, a check for life and a wait', async context => {
  const echo = frame(2, [0xF4, 0x63, 0x11, 0x01]);
  const first = Buffer.concat([echo, frame(0x12), unitSays(0x7F, 0x11, 0x78), unitSays(0x51, 0x01)]);
  const { port, heard } = await gateway(context, first);
  await sendReset('127.0.0.1', { port });
  assert.equal(heard[0], '000000040001f4631101');
  await new Promise(resolve => setTimeout(resolve, 50));
  assert.equal(heard[1], '000000010013f4');
});

test('a refusal and silence are reported', async context => {
  const refusing = await gateway(context, unitSays(0x7F, 0x11, 0x22));
  await assert.rejects(sendReset('127.0.0.1', { port: refusing.port }), /refused/);
  const silent = await gateway(context);
  await assert.rejects(sendReset('127.0.0.1', { port: silent.port, wait: 100 }), /did not answer/);
});

test('a first start is not counted as failed, unless the reset was not sent', async () => {
  const fake = await FakeUnit.create();
  const unit = new Unit(fake);
  await fs.mkdir(fake.path(FOLDER), { recursive: true });
  await fs.writeFile(fake.path(at('attempt')), '1\n');
  await fs.writeFile(fake.path(PAGE_LOG), 'load: attempt recorded\n');
  const there = () => fs.access(fake.path(at('attempt'))).then(() => true, () => false);
  const find = async () => ['169.254.0.10'];
  await assert.rejects(restart(unit, '169.254.1.1', { find, send: async () => { throw new Error('no'); } }));
  assert.equal(await there(), true);
  await restart(unit, '169.254.1.1', { find, send: async () => {} });
  assert.equal(await there(), false);
  await assert.rejects(restart(unit, '169.254.1.1', { find: async () => [] }), /gateway/);
  await assert.rejects(restart(unit, '169.254.1.1', { find: async () => ['a', 'b'] }), /More than one car/);
});
