// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the phone takes a script update only as pack_script.py signed it, and only from the app's own key
const assert = require('node:assert/strict');
const { execFileSync } = require('node:child_process');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const test = require('node:test');

const repository = join(__dirname, '..', '..');
const run = (program, ...args) => execFileSync(program, args, { stdio: ['pipe', 'pipe', 'ignore'] }).toString().trim();
const EDIT = `import sys, zipfile
source, target, name, how = sys.argv[1:]
with zipfile.ZipFile(source) as old, zipfile.ZipFile(target, 'w') as new:
    for item in old.infolist():
        if how == 'strip' and item.filename.startswith('META-INF/'): continue
        data = old.read(item.filename)
        new.writestr(item.filename, data + b'x' if how == 'change' and item.filename == name else data)
    if how == 'add': new.writestr(name, b'more')`;

async function key(folder, name) {
  const store = join(folder, name + '.p12');
  run('keytool', '-genkeypair', '-keyalg', 'RSA', '-keysize', '2048', '-dname', 'CN=' + name, '-alias', name,
    '-keystore', store, '-storepass', 'secret1');
  run('keytool', '-exportcert', '-alias', name, '-keystore', store, '-storepass', 'secret1', '-file', store + '.cer');
  return { store, certificate: store + '.cer' };
}

test('a script update is taken only when it is whole and signed with the app\'s key', { timeout: 120000 }, async t => {
  const folder = await fs.mkdtemp(join(tmpdir(), 'signed-'));
  const json = join(__dirname, 'libs', 'json.jar');
  const core = join(repository, 'android', 'app', 'src', 'main', 'java', 'ro', 'hucraft', 'nbtmonitor', 'core');
  run('javac', '--release', '17', '-cp', json, '-d', folder, join(__dirname, 'SignedCheck.java'),
    ...['SignedPackage', 'Payload', 'App', 'Elf', 'UserError'].map(name => join(core, name + '.java')));
  const open = (jar, certificate) => run('java', '-cp', `${folder}:${json}`, 'SignedCheck', jar, certificate);

  const [own, other] = [await key(folder, 'own'), await key(folder, 'other')];
  const version = JSON.parse(await fs.readFile(join(repository, 'build', 'payload', 'payload.json'))).version;
  const made = join(repository, 'build', `NBTmonitor-${version}.jar`);
  t.after(() => fs.rm(made, { force: true }));
  run('python3', '-B', join(repository, 'tools', 'release', 'pack_script.py'), own.store, 'own', '-storepass', 'secret1');

  assert.equal(open(made, own.certificate), 'ok ' + version);
  assert.equal(open(made, other.certificate), 'The update is not signed with this app\'s key.');
  const edited = async (how, name) => {
    const target = join(folder, how + '.jar');
    run('python3', '-I', '-c', EDIT, made, target, name, how);
    return open(target, own.certificate);
  };
  assert.equal(await edited('change', 'dids.cfg'), 'The update file is damaged.');
  assert.equal(await edited('add', 'extra.bin'), 'The update is not signed with this app\'s key.');
  assert.equal(await edited('strip', '-'), 'The update is not signed with this app\'s key.');
});
