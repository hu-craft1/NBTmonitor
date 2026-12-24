// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the page of the installer: it shows what the program answers and asks it for the next step
const api = window.nbtmonitor;
const $ = id => document.getElementById(id);

const STATES = {
  none: ['Neinstalat', '', 'NBTmonitor nu este pe unitate.'],
  incomplete: ['Incomplet', 'bad', 'O copiere a fost întreruptă. Instalează din nou.'],
  waiting: ['Instalat', 'wait', 'Apasă „Repornește NBT” ca să pornească.'],
  trial: ['Se verifică', 'wait', 'La prima pornire așteaptă 2 minute fără să iei contactul.'],
  working: ['Funcționează', 'good', 'Îl găsești în MENU → Vehicle information → NBTmonitor.'],
  blocked: ['Oprit', 'bad', 'Protecția de pornire l-a oprit. Instalează din nou.'],
  removing: ['Se dezinstalează', 'wait', 'Repornește NBT, apoi conectează-te din nou ca să termine.'],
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
  $('link').textContent = connected ? 'Conectat' : 'Neconectat';
  $('link').className = 'pill' + (connected ? ' good' : '');
}

function show(status) {
  const [title, kind, detail] = STATES[status.state];
  installed = status.state !== 'none' && status.state !== 'removing';
  const older = installed && status.current === false;
  $('badge').textContent = older ? 'Actualizare disponibilă' : title;
  $('badge').className = 'pill ' + (older ? 'wait' : kind);
  $('detail').textContent = older ? 'Pe unitate este altă versiune decât cea din acest installer.' : detail;
  $('install').textContent = !installed ? 'Instalează' : older ? 'Actualizează' : 'Reinstalează';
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
  $('detail').textContent = 'Conectează-te ca să vezi ce este pe unitate.';
  refresh();
  say(text);
}

$('connect-form').addEventListener('submit', async event => {
  event.preventDefault();
  const input = { host: $('host').value.trim(), port: Number($('port').value), password: $('password').value };
  const result = await ask('connect', input, 'Mă conectez…');
  if (!result) return;
  connected = true;
  show(result.status);
  refresh();
  if (result.removal === 'removed') say('Dezinstalarea s-a terminat.');
});

$('search').addEventListener('click', async () => {
  const found = await ask('search', null, 'Caut unitatea pe cablu…');
  if (found === null) say('Nu am găsit unitatea. Verifică cablul și contactul.', true);
  if (!found) return;
  $('host').value = found.host;
  $('port').value = found.port;
  say('Am găsit-o la ' + found.host + '.');
});

$('install').addEventListener('click', async () => {
  $('bar').hidden = false;
  $('bar').value = 0;
  const status = await ask('install', null, 'Instalez…');
  $('bar').hidden = true;
  if (!status) return;
  show(status);
  refresh();
  say('Instalat. Acum apasă „Repornește NBT”.');
});

$('remove').addEventListener('click', async () => {
  if (!await confirmed('Dezinstalezi NBTmonitor?', 'Fișierele se șterg după repornirea unității.')) return;
  const result = await ask('remove', null, 'Dezinstalez…');
  if (!result) return;
  show(result.status);
  refresh();
  if (result.outcome === 'restart') say('Oprit. Repornește NBT, apoi conectează-te din nou ca să se șteargă.');
});

$('restart').addEventListener('click', async () => {
  if (!await confirmed('Repornești unitatea?', 'Ecranul se stinge puțin, iar installerul se deconectează.')) return;
  working = true;
  refresh();
  say('Trimit repornirea…');
  const answer = await api.restart();
  working = false;
  if (answer.error) { refresh(); say(answer.error, true); }
  else disconnected('Unitatea repornește. Conectează-te din nou după ce pornește.');
});

$('logs').addEventListener('click', async () => {
  const files = await ask('logs', null, 'Citesc logurile…');
  if (!files) return;
  say('Loguri salvate. ');
  const link = document.createElement('a');
  link.textContent = 'Arată-le în folder';
  link.addEventListener('click', () => api.showFolder(files[0]));
  $('message').append(link);
});

api.onProgress(step => {
  $('bar').value = 100 * step.done / step.total;
  say(step.text + '…');
});
api.onLost(() => disconnected('Conexiunea cu unitatea s-a întrerupt.'));
api.build().then(answer => {
  if (answer.error) say(answer.error, true);
  else $('build').textContent = '· versiunea ' + answer.value.version;
});

$('accept').addEventListener('change', () => { $('accepted').disabled = !$('accept').checked; });
$('accepted').addEventListener('click', () => { localStorage.setItem('accepted', 'yes'); $('terms').close(); });
$('terms').addEventListener('cancel', event => event.preventDefault());
if (localStorage.getItem('accepted') !== 'yes') $('terms').showModal();
refresh();
