// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what the window can ask for, apart from Electron so that it can be tested
const { connect } = require('./core/ssh');
const { Unit } = require('./core/unit');
const { loadPayload } = require('./core/payload');
const { install, askRemoval, finishRemoval } = require('./core/install');
const { status, saveLogs } = require('./core/status');
const { restart } = require('./core/restart');
const { findHeadUnit } = require('./core/search');
const { UserError } = require('./core/errors');

module.exports = function jobs({ payloadFolder, chooseFolder, send, open = connect, restartUnit = restart }) {
  let session = null;

  const unit = () => {
    if (!session) throw new UserError('You are not connected to the head unit.');
    return new Unit(session);
  };
  // the files are read again each time, so that a new build is taken without starting the installer again
  const build = () => loadPayload(payloadFolder);
  const state = async () => status(unit(), await build().catch(() => null));
  const drop = () => { session?.close(); session = null; };

  return {
    async build() {
      const { version, built } = await build();
      return { version, built };
    },
    search: () => findHeadUnit(),
    async connect({ host, port, password }) {
      drop();
      const opened = await open({ host, port, password }, () => {
        if (session !== opened) return;
        session = null;
        send('lost', null);
      });
      session = opened;
      const removal = await finishRemoval(unit());
      return { removal, status: await state() };
    },
    disconnect: async () => drop(),
    status: state,
    async install(input) {
      const payload = await build();
      const report = (text, done, total) => send('progress', { text, done, total });
      await install(unit(), payload, report, input?.cylinders === 6 ? 6 : 4);
      return state();
    },
    async remove() {
      const outcome = await askRemoval(unit());
      return { outcome, status: await state() };
    },
    async restart() {
      await restartUnit(unit(), session.localAddress);
      drop();
    },
    async logs() {
      const link = unit();
      const target = await chooseFolder();
      return target ? saveLogs(link, target) : null;
    },
  };
};
