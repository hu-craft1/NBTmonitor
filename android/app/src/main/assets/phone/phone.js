// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// on the phone: the requests the pc window makes go to the app around this page, and a few words differ
(() => {
  const waiting = new Map();
  const heard = {};
  let last = 0;
  const ask = name => input => new Promise(resolve => {
    waiting.set(++last, resolve);
    window.phone.ask(last, name, JSON.stringify(input ?? {}));
  });
  window.nbtmonitorReply = (id, answer) => {
    waiting.get(id)?.(answer);
    waiting.delete(id);
  };
  window.nbtmonitorEvent = (name, data) => heard[name]?.(data);
  const names = ['build', 'search', 'connect', 'disconnect', 'status', 'install', 'remove', 'restart', 'logs'];
  window.nbtmonitor = Object.fromEntries(names.map(name => [name, ask(name)]));
  window.nbtmonitor.onProgress = listener => { heard.progress = listener; };
  window.nbtmonitor.onLost = listener => { heard.lost = listener; };
  window.nbtmonitor.showFolder = () => window.phone.showDownloads();

  const cable = document.querySelector('[data-page="safety"] li');
  cable.textContent = 'ENET cable from the OBD port into a USB-C to Ethernet adapter in this phone';

  const help = document.createElement('div');
  help.className = 'net';
  help.innerHTML = `<p id="car-net"></p>
    <details><summary>The phone has no address on the car's network?</summary>
    <p>In the phone's settings open <b>Connections → More connection settings → Ethernet</b>. Switch Ethernet off,
    set a static address, save, and switch it on again:</p>
    <p>IP <b>169.254.10.10</b> · mask <b>255.255.0.0</b><br>gateway <b>169.254.10.1</b> · DNS <b>8.8.8.8</b></p>
    <p>Switch mobile data and Wi-Fi off while you install.</p>
    <button type="button" id="settings">Open phone settings</button></details>`;
  document.querySelector('[data-page="connect"]').append(help);
  help.querySelector('#settings').addEventListener('click', () => window.phone.openSettings());

  const show = () => {
    const address = window.phone.carAddress();
    const line = document.getElementById('car-net');
    line.textContent = address ? 'Car network found: this phone is ' + address + '.'
      : 'This phone has no address on the car\'s network yet.';
    line.className = address ? 'good' : 'wait';
  };
  show();
  setInterval(show, 2000);
})();
