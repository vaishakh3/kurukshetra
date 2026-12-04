// All sound is synthesised at runtime with WebAudio: no samples, no network, no recorded voices.
export class Sound {
  constructor(settings) { this.s = settings; this.ctx = null; }
  start() {
    if (this.ctx) { this.ctx.resume(); return; }
    const C = this.ctx = new AudioContext(); this.master = C.createGain(); this.master.connect(C.destination);
    this.sfx = C.createGain(); this.sfx.connect(this.master); this.amb = C.createGain(); this.amb.connect(this.master); this.mus = C.createGain(); this.mus.connect(this.master);
    const n = C.sampleRate * 2, buf = C.createBuffer(1, n, C.sampleRate), d = buf.getChannelData(0);
    for (let i = 0; i < n; i++) d[i] = Math.random() * 2 - 1; this.noise = buf;
    // wind bed
    const src = C.createBufferSource(); src.buffer = buf; src.loop = true; const f = this.windF = C.createBiquadFilter(); f.type = 'bandpass'; f.frequency.value = 320; f.Q.value = 0.6;
    this.windG = C.createGain(); this.windG.gain.value = 0.10; src.connect(f).connect(this.windG).connect(this.amb); src.start();
    // crowd/battle bed
    const s2 = C.createBufferSource(); s2.buffer = buf; s2.loop = true; s2.playbackRate.value = 0.5; const f2 = C.createBiquadFilter(); f2.type = 'lowpass'; f2.frequency.value = 700;
    this.crowdG = C.createGain(); this.crowdG.gain.value = 0; s2.connect(f2).connect(this.crowdG).connect(this.amb); s2.start();
    // drone (tanpura-like) for quiet scenes
    this.droneG = C.createGain(); this.droneG.gain.value = 0; this.droneG.connect(this.mus);
    for (const [fr, g] of [[73.4, 0.5], [110, 0.35], [146.8, 0.3], [220.3, 0.12], [293.9, 0.06]]) {
      const o = C.createOscillator(); o.type = 'triangle'; o.frequency.value = fr; const og = C.createGain(); og.gain.value = g * 0.25;
      const l = C.createOscillator(); l.frequency.value = 0.07 + Math.random() * 0.1; const lg = C.createGain(); lg.gain.value = g * 0.1; l.connect(lg).connect(og.gain); l.start();
      o.connect(og).connect(this.droneG); o.start();
    }
    this.applyVolumes();
  }
  applyVolumes() { if (!this.ctx) return; this.master.gain.value = this.s.volMaster; this.sfx.gain.value = this.s.volSfx; this.amb.gain.value = this.s.volAmb; this.mus.gain.value = this.s.volMusic; }
  ramp(p, v, t = 1.5) { if (!this.ctx) return; p.cancelScheduledValues(this.ctx.currentTime); p.setTargetAtTime(v, this.ctx.currentTime, t / 3); }
  mood({ wind = 0.1, crowd = 0, drone = 0 }, t = 2) { if (!this.ctx) return; this.ramp(this.windG.gain, wind, t); this.ramp(this.crowdG.gain, crowd, t); this.ramp(this.droneG.gain, drone, t); }
  tone(freq, dur, { type = 'sine', gain = 0.2, attack = 0.005, when = 0, slide = 0, out = null } = {}) {
    if (!this.ctx) return; const C = this.ctx, t0 = C.currentTime + when, o = C.createOscillator(), g = C.createGain();
    o.type = type; o.frequency.setValueAtTime(freq, t0); if (slide) o.frequency.exponentialRampToValueAtTime(freq * slide, t0 + dur);
    g.gain.setValueAtTime(0, t0); g.gain.linearRampToValueAtTime(gain, t0 + attack); g.gain.exponentialRampToValueAtTime(0.0005, t0 + dur);
    o.connect(g).connect(out || this.sfx); o.start(t0); o.stop(t0 + dur + 0.05);
  }
  burst(dur, { freq = 800, q = 1, gain = 0.3, type = 'bandpass', when = 0, slide = 0 } = {}) {
    if (!this.ctx) return; const C = this.ctx, t0 = C.currentTime + when, s = C.createBufferSource(), f = C.createBiquadFilter(), g = C.createGain();
    s.buffer = this.noise; f.type = type; f.frequency.setValueAtTime(freq, t0); if (slide) f.frequency.exponentialRampToValueAtTime(freq * slide, t0 + dur); f.Q.value = q;
    g.gain.setValueAtTime(gain, t0); g.gain.exponentialRampToValueAtTime(0.0005, t0 + dur); s.connect(f).connect(g).connect(this.sfx); s.start(t0, Math.random()); s.stop(t0 + dur + 0.05);
  }
  bell(when = 0, f = 1760) { for (const [m, g] of [[1, 0.16], [2.76, 0.07], [5.4, 0.04]]) this.tone(f * m, 1.1, { gain: g, when }); }
  // Vasu's call: three notes, the last one falls. Rising variant is "somebody else's brother".
  tune(falling = true, when = 0) {
    const n = falling ? [587, 698, 494] : [494, 587, 698];
    n.forEach((f, i) => this.tone(f, 0.5, { type: 'triangle', gain: 0.14, when: when + i * 0.42, attack: 0.04, slide: i === 2 ? (falling ? 0.84 : 1.12) : 1 }));
  }
  conch(when = 0, f = 233, dur = 3.2) {
    for (const [m, g] of [[1, 0.2], [2, 0.12], [3, 0.07], [4.02, 0.03]]) {
      if (!this.ctx) return; const C = this.ctx, t0 = C.currentTime + when, o = C.createOscillator(), gg = C.createGain(); o.type = 'sawtooth';
      o.frequency.setValueAtTime(f * m * 0.94, t0); o.frequency.linearRampToValueAtTime(f * m, t0 + 0.5);
      gg.gain.setValueAtTime(0, t0); gg.gain.linearRampToValueAtTime(g * 0.5, t0 + 0.4); gg.gain.setValueAtTime(g * 0.5, t0 + dur - 0.6); gg.gain.linearRampToValueAtTime(0, t0 + dur);
      const lp = C.createBiquadFilter(); lp.type = 'lowpass'; lp.frequency.value = 1100; o.connect(lp).connect(gg).connect(this.sfx); o.start(t0); o.stop(t0 + dur + 0.1);
    }
  }
  hoof(g = 0.2) { this.burst(0.07, { freq: 160, q: 2, gain: g, type: 'lowpass' }); }
  step(g = 0.07) { this.burst(0.06, { freq: 500, q: 0.7, gain: g }); }
  clash() { this.burst(0.18, { freq: 3200, q: 3, gain: 0.3 }); this.tone(1250, 0.35, { type: 'square', gain: 0.05 }); this.tone(1870, 0.3, { type: 'square', gain: 0.04 }); }
  thud() { this.burst(0.25, { freq: 120, q: 1, gain: 0.5, type: 'lowpass' }); this.tone(70, 0.3, { gain: 0.3, slide: 0.5 }); }
  whoosh() { this.burst(0.3, { freq: 500, q: 1.5, gain: 0.22, slide: 4 }); }
  cue() { this.tone(330, 0.16, { type: 'triangle', gain: 0.10 }); }
  clean() { this.tone(660, 0.12, { type: 'triangle', gain: 0.12 }); this.tone(990, 0.2, { type: 'triangle', gain: 0.10, when: 0.07 }); }
  ui() { this.tone(520, 0.06, { type: 'triangle', gain: 0.06 }); }
  twang() { this.tone(180, 0.5, { type: 'sawtooth', gain: 0.12, slide: 0.6 }); this.whoosh(); }
  trumpet(g = 0.16) { const f = 380 + Math.random() * 60; for (const m of [1, 1.51, 2.02]) this.tone(f * m, 1.1, { type: 'sawtooth', gain: g / m, attack: 0.08, slide: 1.55 }); this.burst(1.0, { freq: 900, q: 2, gain: g * 0.7, slide: 1.8 }); }
  drum(when = 0) { this.tone(95, 0.4, { gain: 0.4, slide: 0.55, when }); this.burst(0.05, { freq: 300, gain: 0.15, when }); }
}
