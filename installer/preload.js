// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the few things the page may ask of the program
const { contextBridge, ipcRenderer } = require('electron');

const jobs = ['build', 'search', 'connect', 'disconnect', 'status', 'install', 'remove', 'restart', 'logs'];
const api = Object.fromEntries(jobs.map(name => [name, input => ipcRenderer.invoke(name, input)]));
api.onProgress = heard => ipcRenderer.on('progress', (_event, step) => heard(step));
api.onLost = heard => ipcRenderer.on('lost', () => heard());
api.showFolder = file => ipcRenderer.send('show-folder', file);
api.choosesEngine = true;

contextBridge.exposeInMainWorld('nbtmonitor', api);
