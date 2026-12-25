// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// which release the phone takes as an update of the app
const assert = require('node:assert/strict');
const { execFileSync } = require('node:child_process');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const test = require('node:test');

const at = name => 'https://github.com/x/y/releases/download/t/' + name;
const release = (names, more = {}) => ({ draft: false, prerelease: false, ...more,
  assets: names.map(name => ({ name, browser_download_url: at(name) })) });

test('only a newer, published HUCraft app is offered', { timeout: 60000 }, async () => {
  const classes = await fs.mkdtemp(join(tmpdir(), 'release-'));
  const json = join(__dirname, 'libs', 'json.jar');
  execFileSync('javac', ['--release', '17', '-cp', json, '-d', classes, join(__dirname, 'ReleaseCheck.java'),
    join(__dirname, '..', 'app', 'src', 'main', 'java', 'ro', 'hucraft', 'nbtmonitor', 'core', 'Release.java')]);
  const pick = (list, installed = '1.1.0', kind = 'app') => execFileSync('java',
    ['-cp', `${classes}:${json}`, 'ReleaseCheck', installed, kind],
    { input: typeof list === 'string' ? list : JSON.stringify(list), stdio: ['pipe', 'pipe', 'ignore'] }).toString().trim();

  const offered = 'HUCraft-1.2.0-release.apk';
  assert.equal(pick([release([offered])]), '1.2.0 ' + at(offered));
  assert.equal(pick([release(['HUCraft-1.2.0.apk']), release(['HUCraft-1.10.0.apk']), release(['HUCraft-1.9.9.apk'])]),
    '1.10.0 ' + at('HUCraft-1.10.0.apk'));
  assert.equal(pick([release(['HUCraft-1.1.0.apk', 'HUCraft-1.0.9.apk'])]), 'none');
  assert.equal(pick([release(['HUCraft-2.0.0.apk'], { draft: true }), release(['HUCraft-2.0.0.apk'], { prerelease: true })]),
    'none');
  assert.equal(pick([release(['NBTmonitor-Installer.exe', 'HUCraft-2.0.0-debug.apk', 'Other-2.0.0.apk'])]), 'none');
  const elsewhere = [{ assets: [{ name: 'HUCraft-9.0.0.apk', browser_download_url: 'https://example.com/a.apk' }] }];
  assert.equal(pick(elsewhere), 'none');
  assert.equal(pick('{"message": "Not Found"}'), 'not a list');
  const both = [release(['HUCraft-1.3.0.apk', 'NBTmonitor-1.0.1.jar', 'NBTmonitor-Installer.exe'])];
  assert.equal(pick(both, '1.0.0', 'script'), '1.0.1 ' + at('NBTmonitor-1.0.1.jar'));
  assert.equal(pick(both, '1.0.1', 'script'), 'none');
});
