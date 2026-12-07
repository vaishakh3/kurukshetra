import { t } from './core.js';
// Names as they are written in Devanagari, set beside the Latin in the speaker line.
const DEVA = { Arjuna: 'अर्जुन', Krishna: 'कृष्ण', Bhishma: 'भीष्म', Drona: 'द्रोण', Kripa: 'कृप', Shalya: 'शल्य', Yudhishthira: 'युधिष्ठिर', Bhima: 'भीम', Ila: 'इला', Dhruva: 'ध्रुव', Mitra: 'मित्र', Vasu: 'वसु', Nakula: 'नकुल', Ghatotkacha: 'घटोत्कच', Kanu: 'कनु' }, NUM = '१२३४५६७८९';
const el = (cls, html = '') => { const d = document.createElement('div'); d.className = cls; d.innerHTML = html; return d; };
export class UI {
  constructor(root, input, sound, settings) {
    this.root = root; this.input = input; this.sound = sound; this.s = settings;
    this.banner = root.appendChild(el('banner', t('UI.Interim')));
    this.objective = root.appendChild(el('objective'));
    this.reticle = root.appendChild(el('reticle', '<svg width="64" height="64" viewBox="0 0 64 64"><circle cx="32" cy="32" r="26" fill="none" stroke="rgba(236,227,207,.35)" stroke-width="1.5"/><circle class="ring" cx="32" cy="32" r="26" fill="none" stroke="#ece3cf" stroke-width="3" stroke-dasharray="163.4" stroke-dashoffset="163.4" transform="rotate(-90 32 32)"/><circle cx="32" cy="32" r="1.6" fill="#f4ead8"/></svg><div class="lbl"></div>'));
    this.ex = root.appendChild(el('ex', '<div class="cue"></div><div class="act"></div><div class="bar"><i></i></div><div class="pips"></div><div class="still"></div>'));
    this.ask = root.appendChild(el('ask')); this.prompt = root.appendChild(el('prompt'));
    this.sub = root.appendChild(el('sub')); this.choices = root.appendChild(el('choices'));
    this.toastEl = root.appendChild(el('toast')); this.fadeEl = root.appendChild(el('fade')); this.card = root.appendChild(el('card'));
    this.menuEl = null; this.menuStack = [];
    for (const e of [this.reticle, this.ex, this.ask, this.prompt, this.sub, this.choices, this.card]) e.style.display = 'none';
    this.toastEl.style.opacity = 0; this.card.style.opacity = 0; this.applySettings();
  }
  applySettings() { document.documentElement.style.setProperty('--ts', this.s.textScale); this.root.classList.toggle('hc', !!this.s.highContrast); this.sub.classList.toggle('nobg', !this.s.subtitleBg); }
  setObjective(o, h) { this.objective.innerHTML = (o ? `<div class="o">${o}</div>` : '') + (h ? `<div class="h">${h}</div>` : ''); }
  setPrompt(action, text) { if (!text) { this.prompt.style.display = 'none'; return; } this.prompt.style.display = ''; const h = `<kbd>${this.input.label(action)}</kbd>${text}`; if (this.prompt.innerHTML !== h) this.prompt.innerHTML = h; }
  showSub(who, text, src, adv) {
    this.sub.style.display = ''; this.sub.innerHTML = (who ? `<div class="who">${/[\u0900-\u097F]/.test(who) ? `<b lang="sa">${who}</b>` : `${DEVA[who] ? `<b lang="sa">${DEVA[who]}</b>` : ''}<span>${who}</span>`}</div>` : '') + `<div class="txt">${text}</div>` + (src ? `<div class="src">${src}</div>` : '') + (adv ? `<div class="adv">${adv}</div>` : '');
  }
  hideSub() { this.sub.style.display = 'none'; }
  setReticle(on, label = '', dwell = 0, known = false) {
    this.reticle.style.display = on ? '' : 'none'; if (!on) return;
    this.reticle.querySelector('.ring').setAttribute('stroke-dashoffset', 163.4 * (1 - Math.min(1, dwell)));
    const l = this.reticle.querySelector('.lbl'); l.textContent = label; l.classList.toggle('known', known);
  }
  setAsk(html) { this.ask.style.display = html ? '' : 'none'; if (html) this.ask.innerHTML = html; }
  setEx(o) {
    this.ex.style.display = o ? '' : 'none'; if (!o) return;
    this.ex.querySelector('.cue').textContent = o.cue || ''; const a = this.ex.querySelector('.act'); a.innerHTML = o.act || ''; a.className = 'act ' + (o.cls || '');
    this.ex.querySelector('.bar i').style.width = (100 * (o.bar || 0)) + '%'; this.ex.querySelector('.pips').textContent = '●'.repeat(o.composure) + '○'.repeat(Math.max(0, o.max - o.composure));
    this.ex.querySelector('.still').innerHTML = o.still || '';
  }
  toast(text, ms = 2600) { this.toastEl.textContent = text; this.toastEl.style.opacity = 1; clearTimeout(this._tt); this._tt = setTimeout(() => this.toastEl.style.opacity = 0, ms); }
  fade(to, sec = 1.2, colour = '#0c0806') { this.fadeEl.style.background = colour; this.fadeEl.style.transitionDuration = (this.s.reduceMotion ? Math.min(sec, 0.3) : sec) + 's'; this.fadeEl.style.opacity = to; return new Promise(r => setTimeout(r, sec * 1000 + 30)); }
  title(a, b, c, hold = 3.2) { return this.titling = this._title(a, b, c, hold); }
  async _title(a, b, c, hold) {
    this.card.innerHTML = `<div class="a">${a}</div><div class="b">${b}</div>` + (c ? `<div class="c">${c}</div>` : ''); this.card.style.display = 'flex';
    await new Promise(r => setTimeout(r, 30)); this.card.style.opacity = 1; await new Promise(r => setTimeout(r, hold * 1000)); this.card.style.opacity = 0;
    await new Promise(r => setTimeout(r, 1200)); this.card.style.display = 'none';
  }
  // Choice list: arrows/W-S + Enter/E, number keys, mouse, or pad. Resolves with the chosen id.
  choose(question, options, isCancelled) {
    return new Promise((resolve, reject) => {
      let sel = 0; const c = this.choices; c.style.display = 'flex';
      c.innerHTML = (question ? `<div class="q">${question}</div>` : '') + options.map((o, i) => `<button data-i="${i}"><span class="n" title="${i + 1}">${NUM[i] || i + 1}</span>${o.text}${o.note ? `<small>${o.note}</small>` : ''}</button>`).join('');
      const bs = [...c.querySelectorAll('button')]; const paint = () => bs.forEach((b, i) => b.classList.toggle('sel', i === sel)); paint();
      const done = i => { cancelAnimationFrame(raf); c.style.display = 'none'; this.sound.ui(); resolve(options[i].id); };
      bs.forEach((b, i) => { b.onclick = () => done(i); b.onmouseenter = () => { sel = i; paint(); }; });
      let raf, padY = 0; const inp = this.input; inp.pressed.clear();
      const tick = () => {
        if (isCancelled?.()) { c.style.display = 'none'; return reject(new Error('cancelled')); }
        raf = requestAnimationFrame(tick); if (this.menuEl) return;
        const ay = inp.pad ? inp.pad.axes[1] : 0, py = Math.abs(ay) > 0.6 ? Math.sign(ay) : 0;
        if (inp.pressed.has('ArrowDown') || inp.pressed.has('KeyS') || (py > 0 && padY <= 0)) { sel = (sel + 1) % bs.length; paint(); this.sound.ui(); }
        if (inp.pressed.has('ArrowUp') || inp.pressed.has('KeyW') || (py < 0 && padY >= 0)) { sel = (sel + bs.length - 1) % bs.length; paint(); this.sound.ui(); }
        padY = py; for (let i = 0; i < bs.length; i++) if (inp.pressed.has('Digit' + (i + 1))) return done(i);
        if (inp.pressed.has('Enter') || inp.pressed.has('KeyE') || inp.padHit?.interact) return done(sel);
      };
      raf = requestAnimationFrame(tick);
    });
  }
  // Generic menu. items: [{text, note, run, disabled}] or raw html via {html}
  menu(title, items, { clear = false, heading = 'h2', tag = '', note = '', onClose = null } = {}) {
    this.closeMenu(true); const m = this.menuEl = this.root.appendChild(el('menu' + (clear ? ' clear' : '')));
    const box = m.appendChild(el('box')); box.innerHTML = `<${heading}>${title}</${heading}>` + (tag ? `<div class="tag">${tag}</div>` : '') + '<div class="list"></div>' + (note ? `<div class="note">${note}</div>` : '');
    const list = box.querySelector('.list'); const bs = [];
    for (const it of items) {
      if (it.html) { const d = el('', it.html); list.appendChild(d); it.bind?.(d); continue; }
      const b = document.createElement('button'); b.innerHTML = it.text + (it.note ? `<small>${it.note}</small>` : ''); b.disabled = !!it.disabled; if (it.disabled) b.style.opacity = .45;
      b.onclick = () => { this.sound.ui(); it.run(); }; list.appendChild(b); if (!it.disabled) bs.push(b);
    }
    let sel = 0; const paint = () => bs.forEach((b, i) => b.classList.toggle('sel', i === sel)); paint(); bs.forEach((b, i) => b.onmouseenter = () => { sel = i; paint(); });
    m._key = e => {
      if (e.target.matches?.('input,select')) return;
      if (e.code === 'ArrowDown' || e.code === 'KeyS') { sel = (sel + 1) % bs.length; paint(); } else if (e.code === 'ArrowUp' || e.code === 'KeyW') { sel = (sel + bs.length - 1) % bs.length; paint(); }
      else if (e.code === 'Enter' || e.code === 'KeyE') { bs[sel]?.click(); } else if (e.code === 'Escape' && onClose) onClose(); else return; e.stopPropagation(); e.preventDefault();
    };
    addEventListener('keydown', m._key, true);
    let prev = {}; m._pad = setInterval(() => {
      const p = [...(navigator.getGamepads?.() || [])].find(g => g && g.connected); if (!p) return; const cur = { d: p.axes[1] > 0.6 || p.buttons[13]?.pressed, u: p.axes[1] < -0.6 || p.buttons[12]?.pressed, a: p.buttons[0]?.pressed, b: p.buttons[1]?.pressed };
      if (cur.d && !prev.d) { sel = (sel + 1) % bs.length; paint(); } if (cur.u && !prev.u) { sel = (sel + bs.length - 1) % bs.length; paint(); } if (cur.a && !prev.a) bs[sel]?.click(); if (cur.b && !prev.b && onClose) onClose(); prev = cur;
    }, 50);
    document.exitPointerLock?.(); return m;
  }
  closeMenu(silent) { if (!this.menuEl) return; removeEventListener('keydown', this.menuEl._key, true); clearInterval(this.menuEl._pad); this.menuEl.remove(); this.menuEl = null; this.input.pressed.clear(); this.input.pending.clear(); this.input.down.clear(); }
  hideHud() { for (const e of [this.reticle, this.ex, this.ask, this.prompt, this.sub, this.choices]) e.style.display = 'none'; this.objective.innerHTML = ''; }
}
