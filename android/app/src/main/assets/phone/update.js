// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the card on the front page that looks for a newer HUCraft or NBTmonitor and gets it
{
  const card = document.createElement('article');
  card.className = 'note update';
  card.innerHTML = '<div><h3>Updates</h3><p></p></div><button type="button">Check for update</button>';
  const text = card.querySelector('p');
  const button = card.querySelector('button');
  const version = window.updates.version();
  let available = false;
  text.textContent = 'HUCraft ' + version;

  // for each piece of news: the words, the button's name, and whether the button waits
  const STATES = {
    checking: () => ['Checking…', 'Check for update', true],
    latest: () => ['Everything is up to date.', 'Check for update'],
    available: news => [[news.app && 'HUCraft ' + news.app, news.script && 'NBTmonitor ' + news.script]
      .filter(Boolean).join(' and ') + ' available.', 'Update'],
    script: news => ['NBTmonitor ' + news.version + ' is on the phone. Connect to the car to update it.',
      news.more ? 'Update' : 'Check for update', news.more],
    downloading: news => ['Downloading… ' + news.percent + '%', 'Update', true],
    confirm: () => ['Confirm the installation in the Android window.', 'Update'],
    error: news => [news.text, available ? 'Update' : 'Check for update'],
  };
  window.hucraftUpdate = news => {
    if (news.state === 'available') available = true;
    if (news.state === 'latest' || (news.state === 'script' && !news.more)) available = false;
    if (news.state === 'script') {
      document.querySelector('.card[data-script="NBTmonitor"] small').textContent = 'version ' + news.version;
      document.getElementById('build').textContent = '· version ' + news.version;
    }
    const [words, name, waits] = STATES[news.state](news);
    text.textContent = words;
    button.textContent = name;
    button.disabled = Boolean(waits);
  };

  button.addEventListener('click', () => {
    if (available) {
      window.hucraftUpdate({ state: 'downloading', percent: 0 });
      window.updates.install();
    } else {
      window.hucraftUpdate({ state: 'checking' });
      window.updates.check();
    }
  });
  document.querySelector('#home .more').before(card);
}
