// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// one SSH session with the head unit: commands with their input, output and exit code
const { Client } = require('ssh2');
const { UserError } = require('./errors');

// the head unit's SSH server is an old one, so old algorithms are offered after the present ones
const ALGORITHMS = {
  serverHostKey: { append: ['ssh-rsa'] },
  kex: { append: ['diffie-hellman-group14-sha1', 'diffie-hellman-group1-sha1', 'diffie-hellman-group-exchange-sha1'] },
  cipher: { append: ['aes128-cbc', 'aes256-cbc', '3des-cbc'] },
  hmac: { append: ['hmac-sha1'] },
};
const lost = () => Object.assign(new UserError('The connection to the head unit was lost.'), { lost: true });

function run(client, command, { input = Buffer.alloc(0), seconds = 60, limit = 8 * 1024 * 1024 } = {}) {
  return new Promise((resolve, reject) => {
    let settled = false;
    let channel;
    const finish = (error, result) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      client.removeListener('close', disconnected);
      if (!error) return resolve(result);
      channel?.close();
      reject(error);
    };
    const disconnected = () => finish(lost());
    const timer = setTimeout(() => finish(new UserError('The head unit did not answer in time: ' + command)), seconds * 1000);
    client.once('close', disconnected);
    client.exec(command, (error, stream) => {
      if (error) return finish(new UserError('The head unit refused the command: ' + error.message));
      if (settled) return stream.close();
      channel = stream;
      const out = [];
      const err = [];
      let size = 0;
      let code = -1;
      stream.on('data', chunk => { size += chunk.length; if (size <= limit) out.push(chunk); });
      stream.stderr.on('data', chunk => err.push(chunk));
      stream.on('exit', status => { if (typeof status === 'number') code = status; });
      stream.on('close', () => finish(size > limit ? new UserError('The answer was too large for: ' + command) : null,
        { code, out: Buffer.concat(out), err: Buffer.concat(err) }));
      stream.end(input);
    });
  });
}

function connect({ host, port = 22, user = 'root', password }, onLost = () => {}) {
  return new Promise((resolve, reject) => {
    const client = new Client();
    let ready = false;
    client.on('error', error => {
      if (ready) return;
      if (error.level === 'client-authentication') reject(new UserError('Wrong password.'));
      else reject(new UserError(`Cannot reach ${host}:${port} (${error.message}). Check the cable and the ignition.`));
    });
    client.once('close', () => (ready ? onLost() : reject(lost())));
    client.once('ready', () => {
      ready = true;
      resolve({
        run: (command, options) => run(client, command, options),
        close: () => client.end(),
        // the PC's address on this link, so that a restart is sent through the same cable
        localAddress: client._sock?.localAddress?.replace(/^::ffff:/, ''),
      });
    });
    client.connect({ host, port, username: user, password, authHandler: ['password'], readyTimeout: 20000,
      keepaliveInterval: 15000, algorithms: ALGORITHMS });
  });
}

module.exports = { connect };
