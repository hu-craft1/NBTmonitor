// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the checksum of the head unit's cksum program: the POSIX CRC-32 of the data followed by its length

const TABLE = new Uint32Array(256);
for (let byte = 0; byte < 256; byte += 1) {
  let value = (byte << 24) >>> 0;
  for (let bit = 0; bit < 8; bit += 1) value = ((value << 1) ^ (value & 0x80000000 ? 0x04c11db7 : 0)) >>> 0;
  TABLE[byte] = value;
}

function cksum(data) {
  let crc = 0;
  const step = byte => { crc = ((crc << 8) ^ TABLE[((crc >>> 24) ^ byte) & 255]) >>> 0; };
  for (const byte of data) step(byte);
  for (let size = data.length; size > 0; size = Math.floor(size / 256)) step(size & 255);
  return ~crc >>> 0;
}

module.exports = { cksum };
