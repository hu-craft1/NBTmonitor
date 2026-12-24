// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the page of the installer: it shows what the program answers and asks it for the next step
const api = window.nbtmonitor;
const $ = id => document.getElementById(id);

const STATES = {
  none: ['Not installed', '', 'NBTmonitor is not on the head unit.'],
  incomplete: ['Incomplete', 'bad', 'A copy was interrupted. Install again.'],
  waiting: ['Installed', 'wait', 'Press “Restart NBT” to start it.'],
  trial: ['Checking', 'wait', 'At the first start, leave the ignition on for 2 minutes.'],
  working: ['Working', 'good', 'Find it in MENU → Vehicle information → NBTmonitor.'],
  blocked: ['Stopped', 'bad', 'The start-up guard stopped it. Install again.'],
  removing: ['Uninstalling', 'wait', 'Restart NBT, then connect again to finish.'],
};
let connected = false;
let installed = false;
let working = false;

function say(text, bad = false) {
  $('message').textContent = text;
  $('message').className = bad ? 'bad' : '';
}

function refresh() {
  for (const button of document.querySelectorAll('[data-needs]')) button.disabled = working || !connected;
  $('remove').disabled = working || !connected || !installed;
  $('connect').disabled = $('search').disabled = working;
  $('link').textContent = connected ? 'Connected' : 'Not connected';
  $('link').className = 'pill' + (connected ? ' good' : '');
}

function show(status) {
  const [title, kind, detail] = STATES[status.state];
  installed = status.state !== 'none' && status.state !== 'removing';
  const older = installed && status.current === false;
  $('badge').textContent = older ? 'Update available' : title;
  $('badge').className = 'pill ' + (older ? 'wait' : kind);
  $('detail').textContent = older ? 'The head unit has a different version from the one in this installer.' : detail;
  $('install').textContent = !installed ? 'Install' : older ? 'Update' : 'Reinstall';
}

// every request shows its failure in the same place and keeps the buttons off while it runs
async function ask(name, input, doing) {
  working = true;
  refresh();
  say(doing);
  const answer = await api[name](input);
  working = false;
  refresh();
  if (answer.error) say(answer.error, true);
  else say('');
  return answer.error ? undefined : answer.value;
}

function confirmed(title, text) {
  $('ask-title').textContent = title;
  $('ask-text').textContent = text;
  $('ask').returnValue = 'no';
  $('ask').showModal();
  return new Promise(resolve => {
    $('ask').addEventListener('close', () => resolve($('ask').returnValue === 'yes'), { once: true });
  });
}

function disconnected(text) {
  connected = installed = false;
  $('badge').textContent = '—';
  $('badge').className = 'pill';
  $('detail').textContent = 'Connect to see what is on the head unit.';
  refresh();
  say(text);
}

$('connect-form').addEventListener('submit', async event => {
  event.preventDefault();
  const input = { host: $('host').value.trim(), port: Number($('port').value), password: $('password').value };
  const result = await ask('connect', input, 'Connecting…');
  if (!result) return;
  connected = true;
  show(result.status);
  refresh();
  if (result.removal === 'removed') say('Uninstall finished.');
});

$('search').addEventListener('click', async () => {
  const found = await ask('search', null, 'Looking for the unit on the cable…');
  if (found === null) say('Unit not found. Check the cable and the ignition.', true);
  if (!found) return;
  $('host').value = found.host;
  $('port').value = found.port;
  say('Found it at ' + found.host + '.');
});

$('install').addEventListener('click', async () => {
  $('bar').hidden = false;
  $('bar').value = 0;
  const status = await ask('install', null, 'Installing…');
  $('bar').hidden = true;
  if (!status) return;
  show(status);
  refresh();
  say('Installed. Now press “Restart NBT”.');
});

$('remove').addEventListener('click', async () => {
  if (!await confirmed('Uninstall NBTmonitor?', 'The files are deleted after the head unit restarts.')) return;
  const result = await ask('remove', null, 'Uninstalling…');
  if (!result) return;
  show(result.status);
  refresh();
  if (result.outcome === 'restart') say('Switched off. Restart NBT, then connect again to delete the files.');
});

$('restart').addEventListener('click', async () => {
  if (!await confirmed('Restart the head unit?', 'The screen goes dark for a while and the installer disconnects.')) return;
  working = true;
  refresh();
  say('Sending the restart…');
  const answer = await api.restart();
  working = false;
  if (answer.error) { refresh(); say(answer.error, true); }
  else disconnected('The head unit is restarting. Connect again once it is up.');
});

$('logs').addEventListener('click', async () => {
  const files = await ask('logs', null, 'Reading the logs…');
  if (!files) return;
  say('Logs saved. ');
  const link = document.createElement('a');
  link.textContent = 'Show them in the folder';
  link.addEventListener('click', () => api.showFolder(files[0]));
  $('message').append(link);
});

api.onProgress(step => {
  $('bar').value = 100 * step.done / step.total;
  say(step.text + '…');
});
api.onLost(() => disconnected('The connection to the head unit was lost.'));
api.build().then(answer => {
  if (answer.error) say(answer.error, true);
  else $('build').textContent = '· version ' + answer.value.version;
});

$('accept').addEventListener('change', () => { $('accepted').disabled = !$('accept').checked; });
$('accepted').addEventListener('click', () => { localStorage.setItem('accepted', 'yes'); $('terms').close(); });
$('terms').addEventListener('cancel', event => event.preventDefault());
if (localStorage.getItem('accepted') !== 'yes') $('terms').showModal();
refresh();
