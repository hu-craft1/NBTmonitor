// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the window of the NBTmonitor installer and the work it asks for
const { app, BrowserWindow, dialog, ipcMain, shell } = require('electron');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const jobs = require('./jobs');
const { UserError } = require('./core/errors');

const PAYLOAD = app.isPackaged ? join(process.resourcesPath, 'payload') : join(__dirname, '..', 'build', 'payload');
let window;
let busy = false;

// one job at a time: two that write to the head unit at once would undo each other
function handle(name, job) {
  ipcMain.handle(name, async (_event, input) => {
    if (busy) return { error: 'Still working on the previous operation.' };
    busy = true;
    try {
      return { value: await job(input) };
    } catch (error) {
      return { error: error instanceof UserError ? error.message : 'Unexpected error: ' + error.message };
    } finally {
      busy = false;
    }
  });
}

async function chooseFolder() {
  const stamp = new Date().toISOString().slice(0, 16).replace(/[T:]/g, '-');
  const chosen = await dialog.showOpenDialog(window, { title: 'Where should the logs be saved?',
    defaultPath: app.getPath('desktop'), properties: ['openDirectory', 'createDirectory'] });
  return chosen.canceled ? null : join(chosen.filePaths[0], 'NBTmonitor-logs-' + stamp);
}

function open() {
  window = new BrowserWindow({ width: 1040, height: 760, minWidth: 860, minHeight: 620, backgroundColor: '#10141b',
    title: 'NBTmonitor · HUCraft', icon: join(__dirname, 'assets', 'icon.png'), autoHideMenuBar: true,
    webPreferences: { preload: join(__dirname, 'preload.js'), contextIsolation: true, sandbox: true } });
  window.removeMenu();
  // the window shows only its own page
  window.webContents.on('will-navigate', event => event.preventDefault());
  window.webContents.setWindowOpenHandler(() => ({ action: 'deny' }));
  window.loadFile(join(__dirname, 'ui', 'index.html'));
}

if (!app.requestSingleInstanceLock()) app.quit();
else {
  app.on('second-instance', () => window?.focus());
  app.on('window-all-closed', () => app.quit());
  app.whenReady().then(() => {
    const send = (channel, data) => window?.webContents.send(channel, data);
    const actions = jobs({ payloadFolder: PAYLOAD, chooseFolder, send });
    for (const [name, job] of Object.entries(actions)) handle(name, job);
    const reveal = file => fs.access(file).then(() => shell.showItemInFolder(file), () => {});
    ipcMain.on('show-folder', (_event, file) => reveal(file));
    open();
  });
}
