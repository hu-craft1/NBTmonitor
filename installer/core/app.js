// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what NBTmonitor puts on the head unit, and where

const FOLDER = '/var/opt/hmi/data/rw/Plugins/Dpf';
const at = name => FOLDER + '/' + name;

const LIBRARY = 'libDpf.so';
const MANIFEST = 'Dpf.manifest';
// the engine's cylinders, picked in the setup: a line for the page, and the images drawn for that many
const CYLINDERS = 'cylinders';
// what tells the engine's oil pressure, as apps/dpf/choices.hpp reads it: a sensor, nothing the app reads (N57) or a
// switch (N47). the engines without a sensor have pictures of their own
const SENSOR = 'oil-sensor';
const OIL = { none: '0', sensor: '1', switch: '2' };
// the language, picked in the setup: a line for the page, and the images and texts drawn in it
const LANGUAGE = 'language';
// the car on the welcome page, picked in the setup: a line that keeps the choice, and its pictures among the images
const CAR = 'car';
// by chassis code. the images of each language show the first one; another one's own pictures are put over them
const CARS = ['f10', 'f11', 'f15', 'f20', 'f21', 'f22', 'f23', 'f25', 'f30', 'f31', 'f32', 'f34', 'f36', 'm3', 'm4'];
// the number or name on that car, typed in the setup: kept so that it is drawn again. empty without one
const PLATE = 'plate';
// whether the car has its particulate filter, as the setup was told: 0 leaves out the filter's page and words
const FILTER = 'filter';
// the xDrive switch, picked in the setup: a line for the page, and the programs of NBTxDrive only on a car with it
const XDRIVE = 'xdrive';
const XDRIVE_PROGRAMS = ['nbt_xdrive_check', 'nbt_xdrive_switch'];
const IMAGES = 'Dpf_ALL_Images.zip';
const TEXTS = 'Dpf_ALL_Texts.zip';
const LANGUAGES = ['ro', 'en', 'fr', 'de'];
// the words over the welcome page of a car with the switch, drawn over its backdrops by the setup
const XDRIVE_PANELS = LANGUAGES.map(code => `xdrive-panel-${code}.png`);
// and in each language the pictures of its button and of what the line under it says
const XDRIVE_PACKS = LANGUAGES.map(code => `xdrive-${code}.zip`);
// the cars with a second drawing for the switch, which takes the usual one's place, and the lit axles over it
const DRIVE_CARS = ['f10'];
const SWITCH_DRAWINGS = DRIVE_CARS.map(car => car + '-xdrive');
const DRIVE_PACKS = DRIVE_CARS.map(car => `drive-${car}.zip`);
const PACKS = LANGUAGES.flatMap(code => [`images-${code}.zip`, `texts-${code}.zip`]);
const DRAWINGS = [...CARS.slice(1), ...SWITCH_DRAWINGS];
const CAR_PACKS = DRAWINGS.flatMap(car => LANGUAGES.map(code => `car-${car}-${code}.zip`));
const NOFILTER_PACKS = ['', ...DRAWINGS.map(car => car + '-')]
  .flatMap(car => LANGUAGES.map(code => `nofilter-${car}${code}.zip`));
// the manifest comes last: without it iDrive does not load the folder
const FILES = [LIBRARY, 'Dpf.xml', TEXTS, IMAGES, 'nbt_sport', 'nbt_dpf', 'dids.cfg', CYLINDERS, SENSOR, LANGUAGE,
  CAR, PLATE, FILTER, XDRIVE, MANIFEST];
const ENGINE_PACKS = ['n57', 'n47'].flatMap(engine => LANGUAGES.map(code => `${engine}-${code}.zip`));
// the build has each language's images and texts, those for six cylinders and each car's under names of their own
const BUILT = [LIBRARY, 'Dpf.xml', 'nbt_sport', 'nbt_dpf', 'dids.cfg', ...PACKS,
  ...LANGUAGES.map(code => `images-${code}-6.zip`), ...CAR_PACKS, ...NOFILTER_PACKS, ...ENGINE_PACKS,
  ...XDRIVE_PROGRAMS, ...XDRIVE_PACKS, ...DRIVE_PACKS, ...XDRIVE_PANELS, MANIFEST];
const PROGRAMS = [LIBRARY, 'nbt_sport', 'nbt_dpf', ...XDRIVE_PROGRAMS];
// marks written by the startup guard of the page
const FLAGS = ['armed', 'attempt', 'disabled', 'restarted', 'restarted-before', 'proven', 'displayed', 'active'];
// what the page keeps itself: the choices of OPTION > Settings
const SETTINGS = ['animations', 'regeneration-alert', 'quick-return'];
// OPTION > Settings > Uninstall was confirmed in the car: the next start of the page empties the folder
const UNINSTALL = 'uninstall';
// the fault codes that the last clearing took away, kept by the reader
const CLEARED = 'cleared-faults';
// a choice of the look of the pages, which this version does not have: it is only removed
const UNUSED = ['theme'];
// up to version 1.4 every language's images and texts were on the head unit, for a menu in the car
const EVERY_FILE = [...FILES, ...XDRIVE_PROGRAMS, ...PACKS, ...FLAGS, ...SETTINGS, ...UNUSED, UNINSTALL, CLEARED]
  .flatMap(name => [name, name + '.tmp']);

const PAGE_LOG = '/fs/ram3/dpf-page.log';
const LOGS = [PAGE_LOG, '/fs/ram3/dpf-reader.log', '/fs/ram3/dpf-xdrive.log'];
const FRAMEWORK = ['libAppFramework.A.so', 'libCoreFramework.A.so'];
const FRAMEWORK_FOLDER = '/opt/hmi/lib/';

// a removal that was asked for is finished once a restart has cleared the second mark
const REMOVAL_ASKED = '/var/opt/hmi/data/rw/.nbtmonitor-remove';
const REMOVAL_WAITS = '/fs/ram3/.nbtmonitor-remove';

module.exports = { FOLDER, at, LIBRARY, MANIFEST, FILES, BUILT, CYLINDERS, SENSOR, OIL, IMAGES, TEXTS, PACKS, LANGUAGES,
  LANGUAGE, CAR, CARS, CAR_PACKS, NOFILTER_PACKS, ENGINE_PACKS, PLATE, FILTER, XDRIVE, XDRIVE_PROGRAMS, XDRIVE_PACKS,
  DRIVE_PACKS, DRIVE_CARS, SWITCH_DRAWINGS, XDRIVE_PANELS, PROGRAMS, UNINSTALL, FLAGS, EVERY_FILE,
  PAGE_LOG, LOGS, FRAMEWORK, FRAMEWORK_FOLDER, REMOVAL_ASKED, REMOVAL_WAITS };
