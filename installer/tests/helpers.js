// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// a pretend head unit in a temporary folder that runs the installer's commands with a real shell, and a pretend build
const { spawn } = require('node:child_process');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { FILES, FRAMEWORK, FRAMEWORK_FOLDER, LIBRARY } = require('../core/app');

// a 32-bit x86 library that offers and needs the given names
function elf(offers = [], needs = []) {
  const names = [Buffer.alloc(1)];
  const symbols = [Buffer.alloc(16)];
  let at = 1;
  for (const [section, list] of [[1, offers], [0, needs]]) {
    for (const name of list) {
      const symbol = Buffer.alloc(16);
      symbol.writeUInt32LE(at, 0);
      symbol[12] = 0x12;
      symbol.writeUInt16LE(section, 14);
      symbols.push(symbol);
      names.push(Buffer.from(name + '\0'));
      at += name.length + 1;
    }
  }
  const table = Buffer.concat(symbols);
  const strings = Buffer.concat(names);
  const header = Buffer.alloc(52);
  header.write('\x7fELF\x01\x01\x01', 'latin1');
  header.writeUInt32LE(52 + table.length + strings.length, 32);
  header.writeUInt16LE(40, 46);
  header.writeUInt16LE(3, 48);
  const sections = Buffer.alloc(120);
  [[11, 52, table.length, 2], [3, 52 + table.length, strings.length, 0]].forEach((values, index) => {
    [4, 16, 20, 24].forEach((field, n) => sections.writeUInt32LE(values[n], 40 * (index + 1) + field));
  });
  return Buffer.concat([header, table, strings, sections]);
}

async function fakeBuild(folder, { stamp = 'one' } = {}) {
  await fs.mkdir(folder, { recursive: true });
  const sums = {};
  for (const name of [...FILES, 'symbols.txt']) {
    let data = Buffer.from(`${name} of build ${stamp}\n`.repeat(40));
    if (name === LIBRARY) data = elf(['pluginAppInfo'], ['app_call', 'core_call', 'memcpy']);
    if (name === 'symbols.txt') data = Buffer.from('libAppFramework.A.so app_call\n' +
      'libCoreFramework.A.so core_call\nlibc.so.3 memcpy\n');
    await fs.writeFile(join(folder, name), data);
    sums[name] = createHash('sha256').update(data).digest('hex');
  }
  const list = { version: '1.0.0', built: '2000-01-01T00:00:00Z', files: sums };
  await fs.writeFile(join(folder, 'payload.json'), JSON.stringify(list));
}

const PREFIXES = ['/var/opt/hmi', '/fs/ram3', FRAMEWORK_FOLDER.slice(0, -1)];

class FakeUnit {
  constructor(root) {
    this.root = root;
    this.commands = [];
    this.localAddress = '169.254.1.1';
    this.failAfter = Infinity;
  }

  static async create(exports = [['app_call'], ['core_call']]) {
    const unit = new FakeUnit(await fs.mkdtemp(join(tmpdir(), 'unit-')));
    await fs.mkdir(unit.path('/var/opt/hmi/data/rw/Plugins'), { recursive: true });
    await fs.mkdir(unit.path('/fs/ram3'), { recursive: true });
    await fs.mkdir(unit.path(FRAMEWORK_FOLDER), { recursive: true });
    for (const [index, name] of FRAMEWORK.entries()) {
      await fs.writeFile(unit.path(FRAMEWORK_FOLDER + name), elf(exports[index]));
    }
    return unit;
  }

  path(path) {
    return this.root + path;
  }

  // a restart empties the RAM disk
  async restart() {
    await fs.rm(this.path('/fs/ram3'), { recursive: true, force: true });
    await fs.mkdir(this.path('/fs/ram3'), { recursive: true });
  }

  run(command, { input = Buffer.alloc(0) } = {}) {
    this.commands.push(command);
    if (this.commands.length > this.failAfter) {
      return Promise.reject(Object.assign(new Error('the cable was pulled'), { lost: true }));
    }
    let local = command;
    for (const prefix of PREFIXES) local = local.replaceAll("'" + prefix, "'" + this.root + prefix);
    return new Promise((resolve, reject) => {
      const shell = spawn('sh', ['-c', local]);
      const out = [];
      const err = [];
      shell.stdout.on('data', chunk => out.push(chunk));
      shell.stderr.on('data', chunk => err.push(chunk));
      shell.on('error', reject);
      shell.on('close', code => resolve({ code, out: Buffer.concat(out), err: Buffer.concat(err) }));
      shell.stdin.on('error', () => {});
      shell.stdin.end(input);
    });
  }

  close() {}
}

module.exports = { elf, fakeBuild, FakeUnit };
