// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the file operations NBTmonitor needs on the head unit, with programs its /bin has: there is no rmdir or head
const { cksum } = require('./cksum');
const { UserError } = require('./errors');

const LARGE = 64 * 1024 * 1024;

// paths are the fixed ones of app.js: none holds a quote or comes from what a person typed
class Unit {
  constructor(session) {
    this.session = session;
  }

  async run(command, options) {
    const { code, out, err } = await this.session.run(command, options);
    if (code !== 0) throw new UserError(`A command failed on the head unit (${code}): ${command}\n${err}`);
    return out;
  }

  async is(flag, path) {
    const { code } = await this.session.run(`test ${flag} '${path}'`);
    if (code !== 0 && code !== 1) throw new UserError('Cannot check on the head unit: ' + path);
    return code === 0;
  }

  exists(path) {
    return this.is('-e', path);
  }

  remove(path) {
    return this.run(`rm -f '${path}'`);
  }

  touch(path) {
    return this.run(`touch '${path}'`);
  }

  // written aside, read back and compared, and only then given its name
  async write(path, data, mode) {
    const aside = path + '.tmp';
    await this.remove(aside);
    await this.run(`cat > '${aside}'`, { input: data, seconds: 120 });
    const back = await this.run(`cat '${aside}'`, { seconds: 120 });
    if (!back.equals(data)) {
      await this.remove(aside);
      throw new UserError('The copy did not arrive whole: ' + path);
    }
    await this.run(`chmod ${mode} '${aside}' && mv '${aside}' '${path}'`);
  }

  async checksum(path) {
    const { code, out } = await this.session.run(`cksum '${path}'`, { seconds: 120 });
    const found = code === 0 && /^\s*(\d+)\s+(\d+)\s/.exec(out.toString('latin1'));
    return found ? { crc: Number(found[1]), size: Number(found[2]) } : null;
  }

  async holds(path, data) {
    const found = await this.checksum(path);
    return Boolean(found) && found.size === data.length && found.crc === cksum(data);
  }

  // a whole file of the head unit, such as one of its libraries, proven complete by its checksum
  async fetch(path) {
    const expected = await this.checksum(path);
    if (!expected || expected.size > LARGE) throw new UserError('Cannot read from the head unit: ' + path);
    for (let attempt = 0; attempt < 3; attempt += 1) {
      const data = await this.run(`cat '${path}'`, { seconds: 300, limit: LARGE });
      if (data.length === expected.size && cksum(data) === expected.crc) return data;
    }
    throw new UserError('The file did not arrive whole from the head unit: ' + path);
  }

  // a log, or nothing when there is none; a link in its place is not followed
  async text(path) {
    if (await this.is('-L', path) || !await this.is('-f', path)) return null;
    return this.run(`cat '${path}'`);
  }
}

module.exports = { Unit };
