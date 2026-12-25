// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the pretend head unit of the installer's tests behind an SSH server with old algorithms, and a pretend gateway
const { generateKeyPairSync } = require('node:crypto');
const fs = require('node:fs/promises');
const net = require('node:net');
const { Server } = require('ssh2');
const { frame } = require('../../installer/core/restart');
const { FakeUnit, elf } = require('../../installer/tests/helpers');

const OLD = { kex: ['diffie-hellman-group14-sha1'], serverHostKey: ['ssh-rsa'], cipher: ['aes128-cbc'],
  hmac: ['hmac-sha1'] };
const KEY = generateKeyPairSync('rsa', { modulusLength: 2048, privateKeyEncoding: { type: 'pkcs1', format: 'pem' },
  publicKeyEncoding: { type: 'pkcs1', format: 'pem' } }).privateKey;

function serve(fake, client) {
  client.on('authentication', context => (context.method === 'password' && context.password === 'secret'
    ? context.accept() : context.reject(['password'])));
  client.on('error', () => {});
  client.on('ready', () => client.on('session', open => open().on('exec', (accept, _reject, info) => {
    const stream = accept();
    const input = [];
    stream.on('data', chunk => input.push(chunk));
    stream.on('end', async () => {
      const result = await fake.run(info.command, { input: Buffer.concat(input) });
      stream.write(result.out);
      stream.stderr.write(result.err);
      stream.exit(result.code);
      stream.end();
    });
  })));
}

// a unit whose libraries offer what the build needs
async function startUnit(payloadFolder) {
  const text = await fs.readFile(payloadFolder + '/symbols.txt', 'latin1');
  const rows = text.split(/\r?\n/).filter(Boolean).map(line => line.split(/\s+/));
  const fake = await FakeUnit.create(['libAppFramework.A.so', 'libCoreFramework.A.so']
    .map(library => rows.filter(row => row[0] === library).map(row => row[1])));
  const server = new Server({ hostKeys: [KEY], algorithms: OLD }, client => serve(fake, client));
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  return { fake, port: server.address().port, close: () => server.close() };
}

async function startGateway() {
  const heard = [];
  const server = net.createServer(socket => socket.on('data', data => {
    heard.push(data.toString('hex'));
    socket.write(frame(0x01, [0x63, 0xF4, 0x51, 0x01]));
  }));
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  return { heard, port: server.address().port, close: () => server.close() };
}

module.exports = { startUnit, startGateway, elf };
