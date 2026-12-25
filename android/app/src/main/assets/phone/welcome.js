// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the words around the list of scripts: a greeting, what the app is for and how it goes
{
  const home = document.getElementById('home');
  const intro = document.createElement('div');
  intro.className = 'intro';
  intro.innerHTML = `<h2>Welcome to HUCraft</h2>
    <p>New pages for your BMW iDrive, installed straight from your phone. No laptop needed.</p>`;
  // the greeting and the snow are for december only; after that they go away by themselves
  if (new Date().getMonth() === 11) {
    intro.insertAdjacentHTML('afterbegin', '<p class="greeting">🎄 Merry Christmas!</p>');
  } else {
    document.getElementById('snow').hidden = true;
  }

  const how = document.createElement('article');
  how.className = 'note';
  how.innerHTML = `<h3>How it works</h3>
    <ol>
      <li>Plug the ENET cable into the car and the adapter into the phone</li>
      <li>Pick a script and connect to the head unit</li>
      <li>Install, restart the NBT and enjoy</li>
    </ol>`;
  const more = document.createElement('p');
  more.className = 'soft more';
  more.textContent = 'More scripts are on the way.';

  home.prepend(intro);
  home.append(how, more);
}
