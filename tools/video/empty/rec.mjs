// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 delirioux
// Plays a script of keys, pads and knobs on Overfall and keeps the sound, every screen and every light.
// node rec.mjs script.json outprefix [full]  -> out.wav (f32 raw), out.px (rgb565 frames), out.led, shots
import fs from 'fs';
const s = JSON.parse(fs.readFileSync(process.argv[2])), out = process.argv[3], full = process.argv[4] === 'full';
const files = new Map(Object.entries(s.files || {}).map(([k, v]) => [k, Uint8Array.from(v)]));
let X; const mem = () => X.memory.buffer, txt = (p, n) => Buffer.from(new Uint8Array(mem(), p, n)).toString('latin1');
function store(op, np, nl, dp, len) {
  const n = txt(np, nl), f = files.get(n), put = (b, k) => { new Uint8Array(mem(), dp, k).set(b.subarray(0, k)); return k; };
  if (op === 0) return f ? put(f, Math.min(len, f.length)) : -1;
  if (op === 1) { files.set(n, new Uint8Array(mem(), dp, len).slice()); return 0; }
  if (op === 2) return f ? f.length : -1;
  if (op === 3) return files.delete(n) ? 0 : -1;
  if (op === 4) { let o = ''; for (const k of [...files.keys()].sort()) { if (o.length + k.length + 1 > len) break; o += k + '\n'; } return put(Uint8Array.from(Buffer.from(o, 'latin1')), o.length); }
  if (op === 5) { if (!f) return -1; const off = new DataView(mem()).getUint32(dp, true), k = Math.max(0, Math.min(len, f.length - off)); return k ? put(f.subarray(off), k) : 0; }
  return -1;
}
X = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(s.wasm || 'build/overfall.wasm')), { env: { vibe_host_store: store, vibe_host_log() {}, vibe_host_request() {} } }).exports;
const SR = 48000; X.vibe_wasm_init(SR); const io = X.vibe_wasm_io();
const N = Math.floor(s.seconds * SR / 128), ev = s.steps.filter(e => e.ev).sort((a, b) => a.t - b.t), shots = s.steps.filter(e => e.shot).sort((a, b) => a.t - b.t);
const wav = new Float32Array(N * 256); let ei = 0, si = 0, fr = 0;
const px = full ? fs.openSync(out + '.px', 'w') : 0, led = full ? fs.openSync(out + '.led', 'w') : 0;
for (let b = 0; b < N; b++) {
  const t = b * 128 / SR;
  while (ei < ev.length && ev[ei].t <= t) { const e = ev[ei++].ev; X.vibe_wasm_event(e[0], e[1], e[2], e[3] || 0, 0); }
  X.vibe_wasm_audio(128, 0);
  const a = new Float32Array(mem(), io, 768); for (let i = 0; i < 128; i++) { wav[b * 256 + i * 2] = a[256 + i]; wav[b * 256 + i * 2 + 1] = a[512 + i]; }
  while (fr / 30 <= t) {
    const p = new Uint8Array(mem(), X.vibe_wasm_draw(), 307200);
    if (full) { fs.writeSync(px, p.slice()); fs.writeSync(led, new Uint8Array(mem(), X.vibe_wasm_leds(), 328).slice()); fs.writeSync(led, new Uint8Array(mem(), X.vibe_wasm_labels(), 48).slice()); }
    while (si < shots.length && shots[si].t <= fr / 30) fs.writeFileSync(out + '_' + shots[si++].shot + '.565', p.slice());
    fr++;
  }
}
fs.writeFileSync(out + '.f32', Buffer.from(wav.buffer)); console.log('frames', fr);
