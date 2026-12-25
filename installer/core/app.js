// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what NBTmonitor puts on the head unit, and where

const FOLDER = '/var/opt/hmi/data/rw/Plugins/Dpf';
const at = name => FOLDER + '/' + name;

const LIBRARY = 'libDpf.so';
const MANIFEST = 'Dpf.manifest';
// the manifest comes last: without it iDrive does not load the folder
const FILES = [LIBRARY, 'Dpf.xml', 'Dpf_ALL_Texts.zip', 'Dpf_ALL_Images.zip', 'nbt_sport', 'nbt_dpf', 'dids.cfg',
  MANIFEST];
const PROGRAMS = [LIBRARY, 'nbt_sport', 'nbt_dpf'];
// marks written by the startup guard of the page
const FLAGS = ['armed', 'attempt', 'disabled', 'proven', 'displayed', 'active'];
// what the page keeps itself: the choice of OPTION > Settings
const SETTINGS = ['cylinders'];
const EVERY_FILE = [...FILES, ...FLAGS, ...SETTINGS].flatMap(name => [name, name + '.tmp']);

const PAGE_LOG = '/fs/ram3/dpf-page.log';
const LOGS = [PAGE_LOG, '/fs/ram3/dpf-reader.log'];
const FRAMEWORK = ['libAppFramework.A.so', 'libCoreFramework.A.so'];
const FRAMEWORK_FOLDER = '/opt/hmi/lib/';

// a removal that was asked for is finished once a restart has cleared the second mark
const REMOVAL_ASKED = '/var/opt/hmi/data/rw/.nbtmonitor-remove';
const REMOVAL_WAITS = '/fs/ram3/.nbtmonitor-remove';

module.exports = { FOLDER, at, LIBRARY, MANIFEST, FILES, PROGRAMS, FLAGS, EVERY_FILE, PAGE_LOG, LOGS, FRAMEWORK,
  FRAMEWORK_FOLDER, REMOVAL_ASKED, REMOVAL_WAITS };
