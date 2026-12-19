'use strict';

window.createWorldAudio = function createWorldAudio() {
  let context;
  let master;
  let muted = false;
  let started = false;
  let ambientTimer;
  let noiseSource;

  function prepare() {
    const AudioContext = window.AudioContext || window.webkitAudioContext;
    if (context || !AudioContext) return Boolean(context);

    context = new AudioContext();
    master = context.createGain();
    master.gain.value = muted ? 0 : .12;
    master.connect(context.destination);

    const filter = context.createBiquadFilter();
    filter.type = 'lowpass';
    filter.frequency.value = 300;
    filter.Q.value = .32;
    const wind = context.createGain();
    wind.gain.value = .018;
    const length = context.sampleRate * 5;
    const buffer = context.createBuffer(1, length, context.sampleRate);
    const samples = buffer.getChannelData(0);
    let low = 0;
    for (let i = 0; i < length; i++) {
      low = low * .985 + (Math.random() * 2 - 1) * .15;
      samples[i] = low * 1.35;
    }
    noiseSource = context.createBufferSource();
    noiseSource.buffer = buffer;
    noiseSource.loop = true;
    noiseSource.connect(filter);
    filter.connect(wind);
    wind.connect(master);
    noiseSource.start();

    const lfo = context.createOscillator();
    const sway = context.createGain();
    lfo.type = 'sine';
    lfo.frequency.value = .045;
    sway.gain.value = 26;
    lfo.connect(sway);
    sway.connect(filter.frequency);
    lfo.start();
    return true;
  }

  function chirp() {
    if (!started || muted || document.hidden || !context) return;
    const notes = 2 + Math.floor(Math.random() * 3);
    const startAt = context.currentTime + .03;
    const root = 1850 + Math.random() * 1550;
    const riseFirst = Math.random() > .5;
    for (let i = 0; i < notes; i++) {
      const from = root + Math.random() * 450;
      const to = from + (riseFirst ? 220 : -240) + (Math.random() - .5) * 200;
      const at = startAt + i * (.1 + Math.random() * .075);
      const voice = context.createOscillator();
      const envelope = context.createGain();
      const volume = .085 + Math.random() * .07;
      voice.type = 'sine';
      voice.frequency.setValueAtTime(from, at);
      voice.frequency.exponentialRampToValueAtTime(Math.max(to, 320), at + .085 + Math.random() * .055);
      envelope.gain.setValueAtTime(.0001, at);
      envelope.gain.exponentialRampToValueAtTime(volume, at + .018);
      envelope.gain.exponentialRampToValueAtTime(.0001, at + .15);
      voice.connect(envelope);
      envelope.connect(master);
      voice.start(at);
      voice.stop(at + .17);
    }
  }

  function scheduleBird() {
    if (!started) return;
    const delay = 5800 + Math.random() * 9900;
    ambientTimer = window.setTimeout(() => {
      if (!muted && !document.hidden) chirp();
      scheduleBird();
    }, delay);
  }

  function start() {
    if (!prepare()) return;
    started = true;
    context.resume().catch(() => {});
    if (muted) master.gain.setTargetAtTime(0, context.currentTime, .08);
    else master.gain.setTargetAtTime(.12, context.currentTime, .8);
    if (ambientTimer === undefined) scheduleBird();
  }

  function click(isAttach = true) {
    if (!started || muted || !context) return;
    const at = context.currentTime;
    const body = context.createOscillator();
    const snap = context.createOscillator();
    const thud = context.createGain();
    const tick = context.createGain();
    body.type = 'triangle';
    body.frequency.setValueAtTime(isAttach ? 670 : 520, at);
    body.frequency.exponentialRampToValueAtTime(165, at + .075);
    thud.gain.setValueAtTime(.0001, at);
    thud.gain.exponentialRampToValueAtTime(.075, at + .009);
    thud.gain.exponentialRampToValueAtTime(.0001, at + .095);
    body.connect(thud);
    thud.connect(master);
    snap.type = 'sine';
    snap.frequency.setValueAtTime(1480 + Math.random() * 240, at);
    snap.frequency.exponentialRampToValueAtTime(650, at + .024);
    tick.gain.setValueAtTime(.0001, at);
    tick.gain.exponentialRampToValueAtTime(.04, at + .003);
    tick.gain.exponentialRampToValueAtTime(.0001, at + .045);
    snap.connect(tick);
    tick.connect(master);
    body.start(at);
    snap.start(at);
    body.stop(at + .11);
    snap.stop(at + .05);
  }

  function setMuted(value) {
    muted = Boolean(value);
    if (!muted && !started) {
      start();
      return muted;
    }
    if (started && context) {
      master.gain.cancelScheduledValues(context.currentTime);
      master.gain.setTargetAtTime(muted ? 0 : .12, context.currentTime, .12);
      if (!muted) context.resume().catch(() => {});
    }
    return muted;
  }

  document.addEventListener('visibilitychange', () => {
    if (!context || !started) return;
    if (document.hidden) context.suspend();
    else if (!muted) context.resume();
  });

  return {
    start,
    click,
    setMuted,
    get muted() { return muted; },
    get supported() { return Boolean(window.AudioContext || window.webkitAudioContext); }
  };
};
