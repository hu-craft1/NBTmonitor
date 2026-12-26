// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the four steps of the setup: which one is shown, which may be opened, and what it says
const api = window.nbtmonitor;
const $ = id => document.getElementById(id);
const all = selector => [...document.querySelectorAll(selector)];

const STEPS = ['safety', 'connect', 'install', 'restart'];
const STATES = {
  none: ['Not installed', '', 'NBTmonitor is not on the head unit.'],
  incomplete: ['Incomplete', 'bad', 'A copy was interrupted. Install again.'],
  waiting: ['Installed', 'wait', 'Restart the head unit to start it.'],
  trial: ['Checking', 'wait', 'At the first start, leave the ignition on for 2 minutes.'],
  working: ['Working', 'good', 'Find it in MENU → Vehicle information → NBTmonitor.'],
  blocked: ['Stopped', 'bad', 'The start-up guard stopped it. Install again.'],
  removing: ['Uninstalling', 'wait', 'Restart the head unit, then connect again to finish.'],
};
const view = { step: 'safety', connected: false, installed: false, working: false };

const accepted = () => localStorage.getItem('accepted') === 'yes';
const allowed = step => step === 'safety' || (step === 'connect' ? accepted() : view.connected);

function say(text, bad = false) {
  $('message').textContent = text;
  $('message').className = bad ? 'bad' : '';
}

function refresh() {
  for (const page of all('[data-page]')) page.hidden = page.dataset.page !== view.step;
  for (const tab of all('[data-step]')) {
    const step = tab.dataset.step;
    tab.disabled = view.working || !allowed(step);
    tab.className = step === view.step ? 'current' : STEPS.indexOf(step) < STEPS.indexOf(view.step) ? 'done' : '';
  }
  for (const button of all('[data-needs]')) button.disabled = view.working || !view.connected;
  $('remove').disabled = view.working || !view.connected || !view.installed;
  $('connect').disabled = $('search').disabled = $('engine').disabled = view.working;
  $('start').disabled = !$('accept').checked;
  $('link').textContent = view.connected ? 'Connected' : 'Not connected';
  $('link').className = 'pill' + (view.connected ? ' good' : '');
}

function go(step) {
  if (!allowed(step)) return;
  view.step = step;
  say('');
  refresh();
}

function show(status) {
  const [title, kind, detail] = STATES[status.state];
  view.installed = status.state !== 'none' && status.state !== 'removing';
  // what the head unit was set up for is picked already
  if (status.cylinders) document.querySelector(`[name="cylinders"][value="${status.cylinders}"]`).checked = true;
  const older = view.installed && status.current === false;
  $('badge').textContent = older ? 'Update available' : title;
  $('badge').className = 'pill ' + (older ? 'wait' : kind);
  $('detail').textContent = older ? 'The head unit has a different version from the one in this setup.' : detail;
  $('install').textContent = !view.installed ? 'Install' : older ? 'Update' : 'Reinstall';
}

// every request shows its failure in the same place and keeps the buttons off while it runs
async function ask(name, input, doing) {
  view.working = true;
  refresh();
  say(doing);
  const answer = await api[name](input);
  view.working = false;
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
  view.connected = view.installed = false;
  go(accepted() ? 'connect' : 'safety');
  say(text);
}
