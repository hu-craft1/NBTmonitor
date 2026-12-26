// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what each button of the setup does
for (const tab of all('[data-step]')) tab.addEventListener('click', () => go(tab.dataset.step));

$('accept').addEventListener('change', () => {
  if (!$('accept').checked) localStorage.removeItem('accepted');
  refresh();
});
$('start').addEventListener('click', () => {
  localStorage.setItem('accepted', 'yes');
  go('connect');
});

$('connect-form').addEventListener('submit', async event => {
  event.preventDefault();
  const input = { host: $('host').value.trim(), port: Number($('port').value), password: $('password').value };
  const result = await ask('connect', input, 'Connecting…');
  if (!result) return;
  view.connected = true;
  show(result.status);
  go('install');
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
  const cylinders = Number(document.querySelector('[name="cylinders"]:checked').value);
  const status = await ask('install', { cylinders }, 'Installing…');
  $('bar').hidden = true;
  if (!status) return;
  show(status);
  go('restart');
  say('Installed. Now restart the head unit.');
});

$('remove').addEventListener('click', async () => {
  if (!await confirmed('Uninstall NBTmonitor?', 'The files are deleted after the head unit restarts.')) return;
  const result = await ask('remove', null, 'Uninstalling…');
  if (!result) return;
  show(result.status);
  refresh();
  if (result.outcome !== 'restart') return;
  go('restart');
  say('Switched off. Restart the head unit, then connect again to delete the files.');
});

$('restart').addEventListener('click', async () => {
  const text = 'The screen goes dark for a while and the setup disconnects.';
  if (!await confirmed('Restart the head unit?', text)) return;
  view.working = true;
  refresh();
  say('Sending the restart…');
  const answer = await api.restart();
  view.working = false;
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

$('accept').checked = accepted();
$('engine').hidden = !api.choosesEngine;
view.step = accepted() ? 'connect' : 'safety';
refresh();
