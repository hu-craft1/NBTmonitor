// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the phone talks to the car's gateway as the pc installer does, whatever the gateway answers
const assert = require('node:assert/strict');
const dgram = require('node:dgram');
const { execFile, execFileSync } = require('node:child_process');
const fs = require('node:fs/promises');
const net = require('node:net');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const test = require('node:test');
const { promisify } = require('node:util');
const { sendReset, frame } = require('../../installer/core/restart');

const done = [0x51, 0x01];
// what the gateway answers to the first request, the second one and so on
const CASES = { plain: [[done]], pending: [[[0x7F, 0x11, 0x78], done]], busy: [[[0x7F, 0x11, 0x21]], [done]],
  alive: [['alive', done]], refused: [[[0x7F, 0x11, 0x22]]], silent: [[]] };

async function gateway(script) {
  const heard = [];
  const server = net.createServer(socket => {
    let asked = 0;
    socket.on('error', () => {});
    socket.on('data', data => {
      heard.push(data.toString('hex'));
      if (data.readUInt16BE(4) !== 0x01) return;
      for (const answer of script[asked] ?? []) {
        socket.write(answer === 'alive' ? frame(0x12) : frame(0x01, [0x63, 0xF4, ...answer]));
      }
      asked += 1;
    });
  });
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  return { heard, port: server.address().port, close: () => server.close() };
}

async function compiled() {
  const classes = await fs.mkdtemp(join(tmpdir(), 'gateway-'));
  const source = join(__dirname, '..', 'app', 'src', 'main', 'java', 'ro', 'hucraft', 'nbtmonitor', 'core');
  execFileSync('javac', ['--release', '17', '-d', classes, join(source, 'Gateway.java'),
    join(source, 'UserError.java'), join(__dirname, 'GatewayCheck.java')]);
  return async (...args) => (await promisify(execFile)('java', ['-cp', classes, 'GatewayCheck', ...args])).stdout.trim();
}

test('a restart ends the same way on the phone and on the pc', { timeout: 60000 }, async () => {
  const check = await compiled();
  for (const [name, script] of Object.entries(CASES)) {
    const pc = await gateway(script);
    const expected = await sendReset('127.0.0.1', { localAddress: '127.0.0.1', port: pc.port, wait: 700 })
      .then(() => 'restarted', error => error.message);
    const phone = await gateway(script);
    assert.equal(await check('reset', String(phone.port)), expected, name);
    assert.deepEqual(phone.heard, pc.heard, name);
    pc.close();
    phone.close();
  }
});

test('the gateway is found by its answer to the question on the cable', { timeout: 60000 }, async () => {
  const check = await compiled();
  const socket = dgram.createSocket('udp4');
  const heard = [];
  socket.on('message', (message, sender) => {
    heard.push(message.toString('hex'));
    socket.send('here', sender.port, sender.address);
  });
  await new Promise(resolve => socket.bind(0, '127.0.0.1', resolve));
  assert.equal(await check('find', String(socket.address().port)), '127.0.0.1');
  assert.deepEqual(heard, [frame(0x11).toString('hex')]);
  socket.close();
});
