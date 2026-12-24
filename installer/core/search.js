// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// looking for the head unit's SSH server on the ENET cable, where every address starts with 169.254
const { execFile } = require('node:child_process');
const net = require('node:net');

const USUAL = '169.254.199.99';
const PORTS = [22, 31];
const AT_ONCE = 64;

// an SSH server speaks first, with a line that starts with "SSH-"
function speaksSsh(host, port, wait = 1500) {
  return new Promise(resolve => {
    const socket = net.connect({ host, port });
    const finish = found => { socket.destroy(); resolve(found); };
    socket.setTimeout(wait, () => finish(false));
    socket.once('data', data => finish(data.toString('latin1').startsWith('SSH-')));
    socket.once('error', () => finish(false));
    socket.once('close', () => resolve(false));
  });
}

// the addresses the PC has already heard from on the cable
function neighbours() {
  return new Promise(resolve => {
    execFile('arp', ['-a'], { timeout: 3000, windowsHide: true }, (error, out) =>
      resolve(error ? [] : out.match(/169\.254\.\d{1,3}\.\d{1,3}/g) ?? []));
  });
}

async function firstOf(hosts, probe) {
  for (let start = 0; start < hosts.length; start += AT_ONCE) {
    const batch = hosts.slice(start, start + AT_ONCE).flatMap(host => PORTS.map(port => ({ host, port })));
    const answers = await Promise.all(batch.map(({ host, port }) => probe(host, port)));
    const found = batch[answers.indexOf(true)];
    if (found) return found;
  }
  return null;
}

// the usual address and the neighbours first, then the block around the usual one
async function findHeadUnit({ probe = speaksSsh, heard = neighbours } = {}) {
  const block = Array.from({ length: 254 }, (_, index) => '169.254.199.' + (index + 1));
  const likely = [...new Set([USUAL, ...await heard()])].filter(host => !host.endsWith('.255'));
  return await firstOf(likely, probe) ?? await firstOf(block.filter(host => !likely.includes(host)), probe);
}

module.exports = { findHeadUnit, speaksSsh, USUAL };
