// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the checksum, the symbol reader and the check of a build's files
const assert = require('node:assert/strict');
const { execFileSync } = require('node:child_process');
const { randomBytes } = require('node:crypto');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const test = require('node:test');
const { cksum } = require('../core/cksum');
const { symbolsOf } = require('../core/elf');
const { loadPayload } = require('../core/payload');
const { elf, fakeBuild } = require('./helpers');

const scratch = () => fs.mkdtemp(join(tmpdir(), 'build-'));

test('the checksum is the one of the cksum program', () => {
  for (const size of [0, 1, 255, 256, 65537]) {
    const data = randomBytes(size);
    assert.equal(cksum(data), Number(String(execFileSync('cksum', { input: data })).split(' ')[0]), String(size));
  }
});

test('the symbol reader tells what a library offers from what it needs', () => {
  const { offers, needs } = symbolsOf(elf(['mine'], ['theirs', 'other']));
  assert.deepEqual([...offers], ['mine']);
  assert.deepEqual([...needs], ['theirs', 'other']);
  assert.throws(() => symbolsOf(Buffer.from('not a library at all, only some text that is long enough to look')));
});

test('a build is taken only as the build wrote it', async () => {
  const folder = await scratch();
  await assert.rejects(loadPayload(folder), /payload\.json/);
  await fakeBuild(folder);
  const build = await loadPayload(folder);
  assert.equal(build.version, '1.0.0');
  assert.equal(build.needs.get('core_call'), 'libCoreFramework.A.so');
  assert.equal(Object.keys(build.files).length, 8);
  await fs.appendFile(join(folder, 'nbt_dpf'), 'x');
  await assert.rejects(loadPayload(folder), /nbt_dpf/);
});
