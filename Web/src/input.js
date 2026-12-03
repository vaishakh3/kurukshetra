// Keyboard + mouse + gamepad mapped to actions. Rebindable; hold actions can be made toggles in settings.
export const defaultBinds = {
  forward: ['KeyW', 'ArrowUp'], back: ['KeyS', 'ArrowDown'], left: ['KeyA', 'ArrowLeft'], right: ['KeyD', 'ArrowRight'],
  interact: ['KeyE', 'Enter'], call: ['KeyQ'], brace: ['Space'], evade: ['ShiftLeft', 'ShiftRight'], stillness: ['KeyF'],
  cycle: ['Tab'], pause: ['Escape', 'KeyP'], skip: ['KeyK'], hint: ['KeyH'],
};
const padMap = { interact: 0, evade: 1, brace: 2, call: 3, cycle: 5, stillness: 4, pause: 9, skip: 8, hint: 12 };
export const keyName = c => c.replace(/^Key/, '').replace('ShiftLeft', 'Shift').replace('Space', 'Space').replace('Escape', 'Esc');

export class Input {
  constructor(canvas, settings) {
    this.canvas = canvas; this.s = settings; this.down = new Set(); this.pressed = new Set(); this.pending = new Set(); this.look = { x: 0, y: 0 };
    this.binds = structuredClone(defaultBinds); Object.assign(this.binds, settings.binds || {});
    this.padPrev = []; this.usingPad = false; this.dragging = false; this.enabled = true;
    addEventListener('keydown', e => {
      if (e.code === 'Tab' || e.code === 'Space' || e.code.startsWith('Arrow')) { if (!e.target.closest?.('.menu')) e.preventDefault(); }
      if (!e.repeat) { this.down.add(e.code); this.pending.add(e.code); } this.usingPad = false;
    });
    addEventListener('keyup', e => this.down.delete(e.code));
    addEventListener('blur', () => this.down.clear());
    canvas.addEventListener('mousedown', e => { this.dragging = true; if (this.s.pointerLock && this.enabled) canvas.requestPointerLock?.()?.catch?.(() => {}); });
    addEventListener('mouseup', () => this.dragging = false);
    addEventListener('mousemove', e => {
      if (document.pointerLockElement === canvas || this.dragging) { this.look.x += e.movementX; this.look.y += e.movementY; }
    });
    canvas.addEventListener('contextmenu', e => e.preventDefault());
  }
  codes(a) { return this.binds[a] || []; }
  held(a) { return this.codes(a).some(c => this.down.has(c)) || !!this.padHeld?.[a]; }
  hit(a) { return this.codes(a).some(c => this.pressed.has(c)) || !!this.padHit?.[a]; }
  consume(a) { const h = this.hit(a); this.codes(a).forEach(c => this.pressed.delete(c)); if (this.padHit) this.padHit[a] = false; return h; }
  label(a) { return this.usingPad ? ({ interact: 'A', evade: 'B', brace: 'X', call: 'Y', cycle: 'RB', stillness: 'LB', skip: 'Back', pause: 'Start', hint: 'D-pad up' })[a] : keyName(this.codes(a)[0] || '?'); }
  move() {
    let x = (this.held('right') ? 1 : 0) - (this.held('left') ? 1 : 0), y = (this.held('forward') ? 1 : 0) - (this.held('back') ? 1 : 0);
    if (this.pad) { const ax = this.pad.axes; if (Math.hypot(ax[0], ax[1]) > 0.2) { x += ax[0]; y -= ax[1]; } }
    const l = Math.hypot(x, y); return l > 1 ? { x: x / l, y: y / l } : { x, y };
  }
  takeLook(dt) {
    const s = this.s.sensitivity; let x = this.look.x * 0.0022 * s, y = this.look.y * 0.0022 * s; this.look.x = this.look.y = 0;
    if (this.pad) { const ax = this.pad.axes; if (Math.abs(ax[2]) > 0.15) x += ax[2] * 2.2 * s * dt; if (Math.abs(ax[3]) > 0.15) y += ax[3] * 1.6 * s * dt; }
    if (this.s.invertY) y = -y; return { x, y };
  }
  poll() {
    this.pad = [...(navigator.getGamepads?.() || [])].find(p => p && p.connected) || null;
    this.pressed = this.pending; this.pending = new Set(); this.padHeld = {}; this.padHit = {};
    if (this.pad) for (const [a, i] of Object.entries(padMap)) {
      const d = !!this.pad.buttons[i]?.pressed; this.padHeld[a] = d;
      if (d && !this.padPrev[i]) { this.padHit[a] = true; this.usingPad = true; } this.padPrev[i] = d;
    }
  }
  endFrame() { }
  rumble(ms = 120, strong = 0.5) { if (this.s.rumble) this.pad?.vibrationActuator?.playEffect?.('dual-rumble', { duration: ms, strongMagnitude: strong, weakMagnitude: strong * 0.6 }).catch?.(() => {}); }
}
