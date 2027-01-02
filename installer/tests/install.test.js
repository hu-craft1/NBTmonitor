// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// installing, updating and removing on a pretend head unit, also cut short
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const test = require('node:test');
const { at, CYLINDERS, SENSOR, FILES, FOLDER, IMAGES, TEXTS, PACKS, LANGUAGE, CAR, CARS, CAR_PACKS } =
  require('../core/app');
const { install, askRemoval, finishRemoval } = require('../core/install');
const { loadPayload, filesFor } = require('../core/payload');
const { status, saveLogs } = require('../core/status');
const { Unit } = require('../core/unit');
const { entries } = require('../core/zip');
const { fakeBuild, FakeUnit } = require('./helpers');

async function setup(exports) {
  const fake = await FakeUnit.create(exports);
  const folder = join(fake.root, 'build');
  await fakeBuild(folder);
  return { fake, unit: new Unit(fake), payload: await loadPayload(folder), folder };
}
const there = path => fs.access(path).then(() => true, () => false);

test('a fresh install arms the page last and matches the build', async () => {
  const { fake, unit, payload, folder } = await setup();
  assert.equal((await status(unit, payload)).state, 'none');
  const steps = [];
  await install(unit, payload, (text, done, total) => steps.push([done, total]));
  assert.deepEqual(steps.at(-1), [FILES.length + 3, FILES.length + 3]);
  const files = filesFor(payload, 4);
  for (const name of FILES) assert.deepEqual(await fs.readFile(fake.path(at(name))), files[name], name);
  assert.equal((await fs.stat(fake.path(at('nbt_dpf')))).mode & 0o777, 0o755);
  assert.equal((await fs.stat(fake.path(at('dids.cfg')))).mode & 0o777, 0o644);
  const writes = fake.commands.filter(command => command.startsWith('chmod 06') || command.startsWith('chmod 07'));
  assert.match(writes.at(-1), /armed/);
  assert.match(writes.at(-2), /Dpf\.manifest/);
  const now = await status(unit, payload);
  assert.equal(now.state, 'waiting');
  assert.equal(now.current, true);
  await fakeBuild(folder, { stamp: 'two' });
  assert.equal((await status(unit, await loadPayload(folder))).current, false);
});

test('an engine of six cylinders gets its own images, and four get theirs back', async () => {
  const { fake, unit, payload } = await setup();
  const kept = name => fs.readFile(fake.path(at(name)));
  assert.equal((await status(unit, payload)).cylinders, null);
  await install(unit, payload, undefined, 6);
  assert.deepEqual(await kept(IMAGES), payload.files['images-en-6.zip']);
  assert.equal(String(await kept(CYLINDERS)), '6\n');
  assert.deepEqual(await status(unit, payload).then(now => [now.cylinders, now.current]), [6, true]);
  await install(unit, payload);
  assert.deepEqual(await kept(IMAGES), payload.files['images-en.zip']);
  assert.equal(String(await kept(CYLINDERS)), '4\n');
  assert.deepEqual(await status(unit, payload).then(now => [now.cylinders, now.current]), [4, true]);
});

test('an N57 gets the six-cylinder images with its own pages over them, a B57 does not', async () => {
  const { fake, unit, payload } = await setup();
  const kept = name => fs.readFile(fake.path(at(name)));
  await install(unit, payload, undefined, 6, 'de', 'f10', null, true, 'none');
  const images = entries(await kept(IMAGES));
  const own = entries(payload.files['n57-de.zip']);
  for (const [name, { data }] of own) assert.deepEqual(images.get(name).data, data, name);
  assert.deepEqual([String(await kept(CYLINDERS)), String(await kept(SENSOR))], ['6\n', '0\n']);
  const told = async () => status(unit, payload).then(now => [now.cylinders, now.oil, now.current]);
  assert.deepEqual(await told(), [6, 'none', true]);
  await install(unit, payload, undefined, 6, 'de');
  assert.deepEqual(await kept(IMAGES), payload.files['images-de-6.zip']);
  assert.deepEqual(await told(), [6, 'sensor', true]);
});

test('an N47 gets the four-cylinder images with the engine page of its oil pressure switch', async () => {
  const { fake, unit, payload } = await setup();
  const kept = name => fs.readFile(fake.path(at(name)));
  await install(unit, payload, undefined, 4, 'de', 'f10', null, true, 'switch');
  const images = entries(await kept(IMAGES));
  const own = entries(payload.files['n47-de.zip']);
  for (const [name, { data }] of own) assert.deepEqual(images.get(name).data, data, name);
  assert.deepEqual([String(await kept(CYLINDERS)), String(await kept(SENSOR))], ['4\n', '2\n']);
  const told = async () => status(unit, payload).then(now => [now.cylinders, now.oil, now.current]);
  assert.deepEqual(await told(), [4, 'switch', true]);
  await install(unit, payload, undefined, 4, 'de');
  assert.deepEqual(await kept(IMAGES), payload.files['images-de.zip']);
  assert.deepEqual(await told(), [4, 'sensor', true]);
});

test('one language goes on the head unit, the one picked in the setup, and it is kept', async () => {
  const { fake, unit, payload } = await setup();
  const kept = name => fs.readFile(fake.path(at(name)));
  assert.equal((await status(unit, payload)).language, null);
  await install(unit, payload);
  assert.equal(String(await kept(LANGUAGE)), 'en\n');
  // an earlier version left every language's images and texts there, for a menu in the car
  for (const name of PACKS) await fs.writeFile(fake.path(at(name)), 'old');
  await install(unit, payload, undefined, 4, 'ro');
  assert.deepEqual(await kept(IMAGES), payload.files['images-ro.zip']);
  assert.deepEqual(await kept(TEXTS), payload.files['texts-ro.zip']);
  assert.equal(String(await kept(LANGUAGE)), 'ro\n');
  for (const name of PACKS) assert.equal(await there(fake.path(at(name))), false, name);
  assert.deepEqual(await status(unit, payload).then(now => [now.language, now.current]), ['ro', true]);
  await install(unit, payload, undefined, 6);
  assert.deepEqual(await kept(IMAGES), payload.files['images-ro-6.zip']);
  await install(unit, payload, undefined, 4, 'de');
  assert.deepEqual(await kept(TEXTS), payload.files['texts-de.zip']);
});

test('only the pictures of the car picked in the setup go on the head unit, and the choice is kept', async () => {
  const { fake, unit, payload } = await setup();
  const kept = name => fs.readFile(fake.path(at(name)));
  const unpacked = async () => new Map([...entries(await kept(IMAGES))].map(([name, entry]) => [name, entry.data]));
  const own = name => entries(payload.files[name]);
  assert.equal((await status(unit, payload)).car, null);
  await install(unit, payload);
  assert.equal(String(await kept(CAR)), 'f10\n');
  assert.deepEqual(await kept(IMAGES), payload.files['images-en.zip']);
  await install(unit, payload, undefined, 6, 'de', 'f30');
  assert.equal(String(await kept(CAR)), 'f30\n');
  const images = await unpacked();
  assert.deepEqual([...images.keys()], ['55004.png', '55005.png', '55006.png', '55100.png', '55920.png']);
  assert.deepEqual(images.get('55004.png'), own('car-f30-de.zip').get('55004.png').data);
  assert.deepEqual(images.get('55100.png'), own('images-de-6.zip').get('55100.png').data);
  for (const name of CAR_PACKS) assert.equal(await there(fake.path(at(name))), false, name);
  assert.deepEqual(await status(unit, payload).then(now => [now.car, now.current]), ['f30', true]);
  await install(unit, payload, undefined, 4);
  assert.equal(String(await kept(CAR)), 'f30\n');
  assert.deepEqual((await unpacked()).get('55004.png'), own('car-f30-de.zip').get('55004.png').data);
  await install(unit, payload, undefined, 4, 'de', 'f10');
  assert.deepEqual(await kept(IMAGES), payload.files['images-de.zip']);
});

// the list of cars stands in the setup's page, in the installer and in the drawing code
test('the setup offers exactly the cars the build draws', async () => {
  const read = path => fs.readFile(join(__dirname, '..', '..', path), 'utf8');
  const drawn = /^CARS = \((.*?)\)$/ms.exec(await read('apps/dpf/panel/car_art.py'))[1].match(/\w+/g);
  assert.deepEqual(CARS, drawn);
  const offered = (await read('installer/ui/index.html')).matchAll(/name="car" value="(\w+)"/g);
  assert.deepEqual([...offered].map(match => match[1]).sort(), [...CARS].sort());
  // the window shows each car's own drawings, so they have to be in the packed installer
  const packed = JSON.parse(await read('package.json')).build.files;
  for (const name of ['car-body', 'car-*-0']) assert.ok(packed.includes(`apps/dpf/panel/renders/cars/*/${name}.png`));
  // the body, and the doors and bonnet that lie over it while they are shut
  const window = await read('installer/ui/index.html');
  const parts = [...window.matchAll(/data-part="([\w-]+)"/g)].map(match => match[1] + '-0');
  assert.deepEqual(parts, ['rear-left-0', 'bonnet-0', 'front-left-0']);
  for (const car of CARS) {
    for (const part of ['body', ...parts]) {
      assert.ok((await read(`apps/dpf/panel/renders/cars/${car}/car-${part}.png`)).length, car + ' ' + part);
    }
  }
});

test('the marks of the startup guard become states, and a new install clears them', async () => {
  const { fake, unit, payload } = await setup();
  await install(unit, payload);
  const mark = name => fs.writeFile(fake.path(at(name)), '1\n');
  await mark('attempt');
  assert.equal((await status(unit, payload)).state, 'trial');
  await mark('proven');
  assert.equal((await status(unit, payload)).state, 'working');
  await mark('disabled');
  assert.equal((await status(unit, payload)).state, 'blocked');
  await install(unit, payload);
  assert.equal((await status(unit, payload)).state, 'waiting');
});

test('nothing is copied when iDrive lacks a function the page needs', async () => {
  const { fake, unit, payload } = await setup([['app_call'], ['something_else']]);
  await assert.rejects(install(unit, payload), /missing functions: 1/);
  assert.equal(await there(fake.path(FOLDER)), false);
});

test('a copy cut anywhere leaves nothing that iDrive would load', async () => {
  const whole = await setup();
  await install(whole.unit, whole.payload);
  for (let cut = 2; cut < whole.fake.commands.length; cut += 7) {
    const { fake, unit, payload } = await setup();
    fake.failAfter = cut;
    await assert.rejects(install(unit, payload));
    fake.failAfter = Infinity;
    // once the page is listed or armed, every file of it has arrived whole
    if (await there(fake.path(at('Dpf.manifest'))) || await there(fake.path(at('armed')))) {
      for (const name of FILES) {
        assert.deepEqual(await fs.readFile(fake.path(at(name))), filesFor(payload, 4)[name], cut + name);
      }
    }
    await install(unit, payload);
    assert.equal((await status(unit, payload)).state, 'waiting');
  }
});

test('a removal is finished only after a restart, and leaves nothing behind', async () => {
  const { fake, unit, payload } = await setup();
  await install(unit, payload);
  for (const name of ['theme', 'restarted', 'restarted-before', 'uninstall', 'cleared-faults']) {
    await fs.writeFile(fake.path(at(name)), '1\n');
  }
  assert.equal(await finishRemoval(unit), null);
  assert.equal(await askRemoval(unit), 'restart');
  assert.equal((await status(unit, payload)).state, 'removing');
  assert.equal(await finishRemoval(unit), 'restart');
  await fake.restart();
  assert.equal(await finishRemoval(unit), 'removed');
  assert.equal(await there(fake.path(FOLDER)), false);
  assert.equal((await status(unit, payload)).state, 'none');
  assert.equal(await askRemoval(unit), 'none');
});

test('installing again cancels a removal, and unknown files or links stop the work', async () => {
  const { fake, unit, payload } = await setup();
  await install(unit, payload);
  await askRemoval(unit);
  await fs.writeFile(fake.path(at('uninstall')), '1\n');  // asked for in the car
  await install(unit, payload);
  assert.equal(await there(fake.path(at('uninstall'))), false);
  await fake.restart();
  assert.equal(await finishRemoval(unit), null);
  assert.equal((await status(unit, payload)).state, 'waiting');
  await fs.writeFile(fake.path(FOLDER + '/notes.txt'), 'mine');
  await askRemoval(unit);
  await fake.restart();
  await assert.rejects(finishRemoval(unit), /notes\.txt/);
  await fs.rm(fake.path(at('dids.cfg')), { force: true });
  await fs.symlink('/etc/hostname', fake.path(at('dids.cfg')));
  await assert.rejects(install(unit, payload), /unusual/);
});

test('the logs are saved, and their absence is said', async () => {
  const { fake, unit } = await setup();
  const target = join(fake.root, 'saved');
  await assert.rejects(saveLogs(unit, target), /no logs yet/);
  await fs.writeFile(fake.path('/fs/ram3/dpf-reader.log'), 'nbt_dpf start\n');
  assert.deepEqual(await saveLogs(unit, target), [join(target, 'dpf-reader.log')]);
});

test('only programs the head unit has are run', async () => {
  const { fake, unit, payload } = await setup();
  await install(unit, payload);
  await status(unit, payload);
  await askRemoval(unit);
  await fake.restart();
  await finishRemoval(unit);
  const list = await fs.readFile(join(__dirname, '..', 'commands.txt'), 'utf8');
  const has = new Set(list.split('\n').filter(line => !line.startsWith('#')).join(' ').split(/\s+/));
  for (const command of fake.commands) {
    for (const part of command.split('&&')) {
      const program = part.trim().split(' ')[0];
      assert.ok(has.has(program) || program === 'test', command);
    }
    assert.doesNotMatch(command, /shutdown|reboot/);
  }
});
