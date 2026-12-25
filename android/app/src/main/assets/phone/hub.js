// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the front page of the app: the list of hucraft scripts; opening one shows its installer
{
  const make = (tag, properties) => Object.assign(document.createElement(tag), properties);
  const header = document.querySelector('header');
  const brand = header.querySelector('.brand');
  brand.classList.add('script');
  const front = make('div', { className: 'brand hub' });
  front.append(make('h1', { textContent: 'HUCraft' }), make('p', { textContent: 'Scripts for BMW NBT' }));
  brand.before(front);

  const home = make('div', { id: 'home' });
  const scripts = make('div', { id: 'scripts' });
  home.append(make('h2', { textContent: 'Scripts' }), scripts);
  const back = make('button', { id: 'back', type: 'button', className: 'quiet', textContent: '‹ All scripts' });
  document.querySelector('main').prepend(back, home);

  const show = list => {
    document.body.classList.toggle('home', list);
    scrollTo(0, 0);
  };
  back.addEventListener('click', () => show(true));

  // the phone's back key: close the question, else return to the list; on the list the app closes
  window.hucraftBack = () => {
    const question = document.getElementById('ask');
    if (question.open) question.close('no');
    else if (!document.body.classList.contains('home')) show(true);
    else return false;
    return true;
  };

  const card = script => {
    const item = make('article', { className: 'card' });
    const words = make('div');
    const version = make('small', { className: 'soft' });
    words.append(make('h3', { textContent: script.name }), make('p', { textContent: script.about }), version);
    const open = make('button', { type: 'button', className: 'main', textContent: 'Open' });
    open.addEventListener('click', () => show(false));
    item.append(make('img', { src: script.icon, alt: '' }), words, open);
    fetch(script.files).then(answer => answer.json()).then(files => {
      version.textContent = 'version ' + files.version;
    });
    return item;
  };

  show(true);
  fetch('phone/catalog.json').then(answer => answer.json()).then(list => scripts.append(...list.map(card)));
}
