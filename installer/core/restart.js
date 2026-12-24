// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// restarting the head unit the one safe way: a diagnostic reset through the car's gateway, never a shell shutdown
const dgram = require('node:dgram');
const net = require('node:net');
const { at, PAGE_LOG } = require('./app');
const { UserError } = require('./errors');

// the gateway's ENET protocol: a length, a message kind, then for diagnostics sender, target and the request
const DIAGNOSTIC = 0x01, ALIVE_ASKED = 0x12, ALIVE_ANSWER = 0x13, IDENTIFY = 0x11;
const TESTER = 0xF4, HEAD_UNIT = 0x63, HARD_RESET = [0x11, 0x01];

function frame(kind, body = []) {
  const head = Buffer.alloc(6);
  head.writeUInt32BE(body.length, 0);
  head.writeUInt16BE(kind, 4);
  return Buffer.concat([head, Buffer.from(body)]);
}

// every address that answers: more than one means more than one car on the cable
function findGateways(localAddress, wait = 3000) {
  return new Promise(resolve => {
    const socket = dgram.createSocket('udp4');
    const found = new Set();
    const finish = () => { clearTimeout(timer); socket.close(); resolve([...found]); };
    const timer = setTimeout(finish, wait);
    socket.on('error', finish);
    socket.on('message', (_message, sender) => found.add(sender.address));
    socket.bind({ address: localAddress, port: 0 }, () => {
      socket.setBroadcast(true);
      socket.send(frame(IDENTIFY), 6811, '169.254.255.255');
    });
  });
}

function sendReset(gateway, { localAddress, port = 6801, wait = 5000 } = {}) {
  return new Promise((resolve, reject) => {
    const socket = net.connect({ host: gateway, port, localAddress });
    const request = frame(DIAGNOSTIC, [TESTER, HEAD_UNIT, ...HARD_RESET]);
    let buffer = Buffer.alloc(0);
    let busy = 0;
    let timer;
    const finish = message => {
      clearTimeout(timer);
      socket.destroy();
      if (message) reject(new UserError(message));
      else resolve();
    };
    const patience = () => { clearTimeout(timer); timer = setTimeout(() => finish('Gateway-ul nu a răspuns.'), wait); };
    const answer = ([first, second, third]) => {
      if (first === 0x51 && second === 0x01) return finish();
      if (first === 0x7F && third === 0x78) return patience();
      if (first === 0x7F && third === 0x21 && ++busy <= 3) return setTimeout(() => socket.write(request), 250);
      finish('Unitatea a refuzat repornirea. Ține apăsat butonul de volum 20 de secunde.');
    };
    patience();
    socket.on('error', error => finish('Nu pot vorbi cu gateway-ul: ' + error.message));
    socket.on('connect', () => socket.write(request));
    socket.on('data', chunk => {
      buffer = Buffer.concat([buffer, chunk]);
      while (buffer.length >= 6 && buffer.length >= 6 + buffer.readUInt32BE(0)) {
        const length = buffer.readUInt32BE(0);
        const kind = buffer.readUInt16BE(4);
        const body = buffer.subarray(6, 6 + length);
        buffer = buffer.subarray(6 + length);
        if (kind === ALIVE_ASKED) socket.write(frame(ALIVE_ANSWER, [TESTER]));
        else if (kind === DIAGNOSTIC && length > 2) answer(body.subarray(2));
      }
      if (buffer.length >= 6 && buffer.readUInt32BE(0) > 4096) finish('Răspuns greșit de la gateway.');
    });
  });
}

// a restart that was asked for is not a failed start, also while a new page is still proving itself.
// Returns how to put the mark back, or nothing when there was no mark to take
async function forgiveStart(unit) {
  if (await unit.exists(at('disabled')) || !await unit.exists(at('attempt'))) return null;
  if (!/load: attempt recorded/.test(String(await unit.text(PAGE_LOG)))) return null;
  await unit.remove(at('attempt'));
  return () => unit.touch(at('attempt'));
}

async function restart(unit, localAddress, { find = findGateways, send = sendReset } = {}) {
  if (!localAddress) throw new UserError('Nu știu prin ce placă de rețea este unitatea. Conectează-te din nou.');
  const gateways = await find(localAddress);
  if (!gateways.length) {
    throw new UserError('Nu găsesc gateway-ul mașinii. Ține apăsat butonul de volum 20 de secunde.');
  }
  if (gateways.length > 1) throw new UserError('Răspund mai multe mașini pe cablu, deci nu trimit repornirea.');
  const putBack = await forgiveStart(unit);
  try {
    await send(gateways[0], { localAddress });
  } catch (error) {
    await putBack?.();
    throw error;
  }
}

module.exports = { restart, sendReset, findGateways, forgiveStart, frame };
