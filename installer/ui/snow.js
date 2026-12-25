// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// for christmas: the button lets it snow over the window
const sky = document.getElementById('sky');
const pen = sky.getContext('2d');
let flakes = [];
let running = 0;
let before = 0;

const between = (low, high) => low + Math.random() * (high - low);
const flake = top => ({ x: between(0, innerWidth), y: top ?? between(-innerHeight, 0), size: between(1.5, 4.5),
  fall: between(35, 90), sway: between(8, 28), phase: between(0, 6.3) });

function fit() {
  sky.width = innerWidth * devicePixelRatio;
  sky.height = innerHeight * devicePixelRatio;
  pen.setTransform(devicePixelRatio, 0, 0, devicePixelRatio, 0, 0);
}

function fall(now) {
  const seconds = Math.min((now - before) / 1000, 0.05);
  before = now;
  pen.clearRect(0, 0, innerWidth, innerHeight);
  pen.fillStyle = '#fff';
  pen.shadowColor = '#4a78b0';
  pen.shadowBlur = 4;
  for (const [index, one] of flakes.entries()) {
    one.y += one.fall * seconds;
    one.phase += seconds;
    pen.beginPath();
    pen.arc(one.x + Math.sin(one.phase) * one.sway, one.y, one.size, 0, 2 * Math.PI);
    pen.fill();
    if (one.y > innerHeight + 6) flakes[index] = flake(-6);
  }
  running = requestAnimationFrame(fall);
}

function snow(on) {
  cancelAnimationFrame(running);
  running = 0;
  flakes = on ? Array.from({ length: 220 }, () => flake(between(-innerHeight / 2, innerHeight))) : [];
  pen.clearRect(0, 0, innerWidth, innerHeight);
  if (on) {
    before = performance.now();
    running = requestAnimationFrame(fall);
  }
  document.body.classList.toggle('winter', on);
  const button = document.getElementById('snow');
  button.textContent = on ? '❄ Stop the snow' : '❄ Let it snow';
  button.setAttribute('aria-pressed', String(on));
}

fit();
addEventListener('resize', fit);
document.getElementById('snow').addEventListener('click', () => snow(!running));
