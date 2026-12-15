'use strict';

const canvas = document.querySelector('#game');
const ctx = canvas.getContext('2d');
const screen = document.querySelector('#screen');
const title = document.querySelector('#screen-title');
const description = document.querySelector('#screen-description');
const eyebrow = document.querySelector('#eyebrow');
const startButton = document.querySelector('#start-button');
const scoreOutput = document.querySelector('#score');

const WIDTH = canvas.width;
const HEIGHT = canvas.height;
const keys = new Set();
let state = 'ready';
let score = 0;
let lastTime = 0;
let spawnTimer = 0;
let shotTimer = 0;
let player;
let stars = [];
let enemies = [];
let shots = [];

function resetGame() {
  score = 0;
  scoreOutput.textContent = '0000';
  player = { x: WIDTH / 2, y: HEIGHT - 54, width: 30, height: 34, speed: 360, invulnerable: 0 };
  stars = Array.from({ length: 90 }, () => ({ x: Math.random() * WIDTH, y: Math.random() * HEIGHT, size: Math.random() * 1.7 + .3, speed: Math.random() * 25 + 12, alpha: Math.random() * .7 + .2 }));
  enemies = [];
  shots = [];
  spawnTimer = .4;
  shotTimer = 0;
}

function showScreen(mode) {
  screen.classList.remove('hidden');
  if (mode === 'ready') {
    eyebrow.textContent = 'EIN KLEINES ARCADE-ABENTEUER';
    title.innerHTML = 'Bereit zum<br><span>Abheben?</span>';
    description.textContent = 'Weiche den Meteoriten aus und schieße dir deinen Weg durch die Galaxie.';
    startButton.innerHTML = 'Spiel starten <span aria-hidden="true">→</span>';
    startButton.focus();
  } else {
    eyebrow.textContent = 'MISSION BEENDET';
    title.innerHTML = 'Game <span>Over</span>';
    description.textContent = `Du hast ${score} ${score === 1 ? 'Punkt' : 'Punkte'} gesammelt. Bereit für eine neue Runde?`;
    startButton.innerHTML = 'Nochmal spielen <span aria-hidden="true">↻</span>';
    startButton.focus();
  }
}

function startGame() {
  resetGame();
  state = 'playing';
  screen.classList.add('hidden');
  lastTime = performance.now();
  requestAnimationFrame(loop);
}

function endGame() {
  if (state !== 'playing') return;
  state = 'over';
  showScreen('over');
}

function spawnEnemy() {
  const radius = 12 + Math.random() * 13;
  enemies.push({
    x: radius + Math.random() * (WIDTH - radius * 2),
    y: -radius,
    radius,
    speed: 100 + Math.random() * 100 + Math.min(score * 1.4, 140),
    drift: (Math.random() - .5) * 45,
    rotation: Math.random() * Math.PI * 2,
    spin: (Math.random() - .5) * 2.2,
    points: Math.round((30 - radius) * 3)
  });
}

function drawBackground(delta) {
  ctx.fillStyle = '#080d1d';
  ctx.fillRect(0, 0, WIDTH, HEIGHT);
  for (const star of stars) {
    star.y += star.speed * delta;
    if (star.y > HEIGHT) { star.y = -2; star.x = Math.random() * WIDTH; }
    ctx.globalAlpha = star.alpha;
    ctx.fillStyle = '#c6d5ff';
    ctx.fillRect(star.x, star.y, star.size, star.size);
  }
  ctx.globalAlpha = 1;
  const glow = ctx.createRadialGradient(WIDTH / 2, HEIGHT, 20, WIDTH / 2, HEIGHT, HEIGHT * .8);
  glow.addColorStop(0, 'rgba(34, 76, 140, .12)');
  glow.addColorStop(1, 'rgba(8, 13, 29, 0)');
  ctx.fillStyle = glow;
  ctx.fillRect(0, 0, WIDTH, HEIGHT);
}

function drawPlayer() {
  ctx.save();
  ctx.translate(player.x, player.y);
  ctx.shadowBlur = 20;
  ctx.shadowColor = '#66f5e4';
  ctx.fillStyle = '#76f5e5';
  ctx.beginPath();
  ctx.moveTo(0, -19);
  ctx.lineTo(14, 15);
  ctx.lineTo(0, 9);
  ctx.lineTo(-14, 15);
  ctx.closePath();
  ctx.fill();
  ctx.shadowBlur = 0;
  ctx.fillStyle = '#e7fffc';
  ctx.beginPath();
  ctx.moveTo(0, -10);
  ctx.lineTo(4, 6);
  ctx.lineTo(-4, 6);
  ctx.closePath();
  ctx.fill();
  ctx.fillStyle = '#ffb56b';
  ctx.beginPath();
  ctx.moveTo(-5, 14);
  ctx.lineTo(0, 24 + Math.random() * 8);
  ctx.lineTo(5, 14);
  ctx.fill();
  ctx.restore();
}

function drawEnemy(enemy) {
  ctx.save();
  ctx.translate(enemy.x, enemy.y);
  ctx.rotate(enemy.rotation);
  ctx.shadowBlur = 15;
  ctx.shadowColor = '#ff628d';
  ctx.fillStyle = '#a83c68';
  ctx.strokeStyle = '#ff8aa6';
  ctx.lineWidth = 2;
  ctx.beginPath();
  for (let i = 0; i < 9; i++) {
    const angle = (Math.PI * 2 * i) / 9;
    const jaggedRadius = enemy.radius * (i % 2 ? .78 : 1 + (i % 3) * .08);
    const x = Math.cos(angle) * jaggedRadius;
    const y = Math.sin(angle) * jaggedRadius;
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.closePath();
  ctx.fill();
  ctx.stroke();
  ctx.restore();
}

function update(delta) {
  for (const star of stars) star.y = (star.y + star.speed * delta) % (HEIGHT + 2);
  const direction = (keys.has('ArrowRight') || keys.has('KeyD') ? 1 : 0) - (keys.has('ArrowLeft') || keys.has('KeyA') ? 1 : 0);
  player.x = Math.max(20, Math.min(WIDTH - 20, player.x + direction * player.speed * delta));
  if (player.invulnerable > 0) player.invulnerable -= delta;

  spawnTimer -= delta;
  if (spawnTimer <= 0) {
    spawnEnemy();
    spawnTimer = Math.max(.34, .95 - score / 1000) * (.65 + Math.random() * .6);
  }
  shotTimer -= delta;
  if (keys.has('Space') && shotTimer <= 0) {
    shots.push({ x: player.x, y: player.y - 19, speed: 540 });
    shotTimer = .22;
  }
  for (const shot of shots) shot.y -= shot.speed * delta;
  shots = shots.filter(shot => shot.y > -10);

  for (const enemy of enemies) {
    enemy.y += enemy.speed * delta;
    enemy.x += enemy.drift * delta;
    enemy.rotation += enemy.spin * delta;
    if (Math.hypot(enemy.x - player.x, enemy.y - player.y) < enemy.radius + 12) endGame();
  }
  enemies = enemies.filter(enemy => enemy.y < HEIGHT + enemy.radius);

  for (let i = enemies.length - 1; i >= 0; i--) {
    const enemy = enemies[i];
    const shotIndex = shots.findIndex(shot => Math.hypot(shot.x - enemy.x, shot.y - enemy.y) < enemy.radius + 5);
    if (shotIndex !== -1) {
      shots.splice(shotIndex, 1);
      enemies.splice(i, 1);
      score += enemy.points;
      scoreOutput.textContent = String(score).padStart(4, '0');
    }
  }
}

function draw() {
  drawBackground(0);
  for (const shot of shots) {
    ctx.fillStyle = '#73fff0';
    ctx.shadowBlur = 12;
    ctx.shadowColor = '#73fff0';
    ctx.fillRect(shot.x - 2, shot.y - 9, 4, 13);
  }
  ctx.shadowBlur = 0;
  for (const enemy of enemies) drawEnemy(enemy);
  if (player && player.invulnerable <= 0) drawPlayer();
}

function loop(now) {
  if (state !== 'playing') return;
  const delta = Math.min((now - lastTime) / 1000, .04);
  lastTime = now;
  update(delta);
  draw();
  if (state === 'playing') requestAnimationFrame(loop);
}

startButton.addEventListener('click', startGame);
window.addEventListener('keydown', event => {
  if (['ArrowLeft', 'ArrowRight', 'Space', 'ArrowUp', 'ArrowDown'].includes(event.code)) event.preventDefault();
  keys.add(event.code);
});
window.addEventListener('keyup', event => keys.delete(event.code));
window.addEventListener('blur', () => keys.clear());

resetGame();
draw();
showScreen('ready');
