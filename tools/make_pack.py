#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
"""
Overfall – builds the Overfall sample pack ("pack/Overfall Pack/"): multisampled instruments and drum kits as
16-bit mono WAVs, one folder each, named so Overfall finds them by themselves (a note in every instrument file name,
C4 = 60; a drum word in every kit file name). Sustained instruments carry a loop ('smpl' chunk) with the seam
crossfaded into the sound, so a held note holds.

  python3 tools/make_pack.py --vsco <VSCO-2-CE> --vcsl <VCSL> --flyfish <flyfish repo> --manta <manta repo> \
                             --daurade <daurade repo> --snapper <snapper repo> [--out pack]

The sources (all free to share, see pack/Overfall Pack/CREDITS.txt):
  VSCO 2 CE and VCSL by Sam Gossner and contributors (CC0 1.0): https://github.com/sgossner/VSCO-2-CE, .../VCSL
  The Steinway D of the bitKlavier Grand Sample Library (CC BY 4.0), as cut for Flyfish
  The drum kits of Daurade and Snapper and the Latin percussion of Manta (CC0 1.0)
Needs numpy and scipy. The same sources always give the same files.
"""
import argparse, glob, os, re, shutil, struct, sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly, butter, sosfilt

SR = 32000
NOTE_PC = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def note_of(name, shift):
    """the MIDI note in a source file name (its own octave convention + shift)"""
    m = re.search(r'(?<![A-Za-z])([A-G])(#|b)?(-?\d)(?!\d)', name)
    if not m:
        return None
    pc = NOTE_PC[m.group(1)] + (1 if m.group(2) == '#' else -1 if m.group(2) == 'b' else 0)
    return 12 * (int(m.group(3)) + 1) + pc + shift


def note_name(n):
    return ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'][n % 12] + str(n // 12 - 1)


def read(path):
    sr, d = wavfile.read(path)
    if d.dtype == np.int16:
        x = d.astype(np.float64) / 32768.0
    elif d.dtype == np.int32:
        x = d.astype(np.float64) / 2147483648.0
    elif d.dtype == np.uint8:
        x = (d.astype(np.float64) - 128.0) / 128.0
    else:
        x = d.astype(np.float64)
    if x.ndim > 1:
        x = x.mean(axis=1)
    if sr != SR:
        g = np.gcd(int(sr), SR)
        x = resample_poly(x, SR // g, int(sr) // g)
    return x


def onset(x, db=-40.0):
    th = np.max(np.abs(x)) * 10 ** (db / 20.0)
    i = int(np.argmax(np.abs(x) > th))
    return max(0, i - int(0.002 * SR))


def pitch(x, lo=25.0, hi=2500.0):
    """the fundamental of a steady stretch (autocorrelation, the first strong peak)"""
    seg = x[int(0.25 * SR):int(0.25 * SR) + 8192]
    if len(seg) < 4096:
        seg = x[:8192]
    seg = seg - seg.mean()
    n = len(seg)
    f = np.fft.rfft(seg, 2 * n)
    ac = np.fft.irfft(f * np.conj(f))[:n]
    ac /= ac[0] + 1e-12
    a, b = int(SR / hi), min(int(SR / lo), n - 1)
    best = a + int(np.argmax(ac[a:b]))
    # the first peak that is nearly as strong (not an octave below)
    for k in range(a, b):
        if ac[k] > 0.9 * ac[best] and ac[k] >= ac[k - 1] and ac[k] >= ac[k + 1]:
            best = k
            break
    return SR / best


def fade_out(x, sec):
    n = min(len(x), int(sec * SR))
    x[len(x) - n:] *= np.linspace(1.0, 0.0, n) ** 2
    return x


def make_loop(x, f0, start, length):
    """a loop from about `start` s, about `length` s long, a whole number of periods, its seam crossfaded"""
    P = SR / f0
    ls = int(start * SR)
    n = max(1, round(length * SR / P))
    target = int(round(ls + n * P))
    w = 384
    best, best_e = target, 1e18
    for le in range(target - int(P), target + int(P) + 1):
        if le + w >= len(x) or ls - w < 0:
            continue
        e = np.sum((x[ls - w:ls + w] - x[le - w:le + w]) ** 2)
        if e < best_e:
            best, best_e = le, e
    le = best
    xf = min(int(0.12 * SR), (le - ls) // 2, ls)
    t = np.linspace(0.0, 1.0, xf)
    y = x[:le].copy()
    y[le - xf:le] = x[le - xf:le] * np.sqrt(1.0 - t) + x[ls - xf:ls] * np.sqrt(t)
    return y, ls, le


def write(path, x, root=None, loop=None):
    x = np.clip(x, -1.0, 1.0)
    pcm = (x * 32767.0).astype('<i2').tobytes()
    fmt = struct.pack('<HHIIHH', 1, 1, SR, SR * 2, 2, 16)
    chunks = b'fmt ' + struct.pack('<I', len(fmt)) + fmt
    if root is not None:                                   # (before the data: Overfall reads the head only)
        nl = 1 if loop else 0
        smpl = struct.pack('<9I', 0, 0, int(1e9 / SR), root, 0, 0, 0, nl, 0)
        if loop:
            smpl += struct.pack('<6I', 0, 0, loop[0], loop[1] - 1, 0, 0)   # (the end is the last sample played)
        chunks += b'smpl' + struct.pack('<I', len(smpl)) + smpl
    chunks += b'data' + struct.pack('<I', len(pcm)) + pcm + (b'\0' if len(pcm) & 1 else b'')
    with open(path, 'wb') as f:
        f.write(b'RIFF' + struct.pack('<I', 4 + len(chunks)) + b'WAVE' + chunks)


def pick(files, shift, prefer):
    """one file per note: the first velocity layer in `prefer` that has it"""
    by = {}
    for f in sorted(files):
        n = note_of(os.path.basename(f), shift)
        if n is None:
            continue
        rank = next((i for i, p in enumerate(prefer) if p in os.path.basename(f)), len(prefer))
        if n not in by or rank < by[n][0]:
            by[n] = (rank, f)
    return {n: f for n, (r, f) in sorted(by.items())}


def thin(notes, step):
    """keep a note every `step` semitones or so"""
    out, last = [], -99
    for n in sorted(notes):
        if n - last >= step:
            out.append(n)
            last = n
    return out


def instrument(out, name, files, shift, prefer, sustain, length, step=3, hp=0.0, gain_db=0.0, loop_at=0.45, loop_len=0.55,
               report=None):
    folder = os.path.join(out, name)
    os.makedirs(folder, exist_ok=True)
    notes = pick(files, shift, prefer)
    keep = thin(notes.keys(), step)
    total = 0
    for n in keep:
        x = read(notes[n])
        x = x[onset(x):]
        if hp > 0:
            x = sosfilt(butter(2, hp / (SR / 2), 'high', output='sos'), x)
        f0 = pitch(x)
        heard = 69 + 12 * np.log2(f0 / 440.0)
        off = heard - n
        off -= 12 * round(off / 12)                       # (an octave wrong: the ear, not the name)
        if abs(off) > 0.6:
            print(f'  ! {name} {note_name(n)}: heard {heard:.2f}', file=sys.stderr)
        x = x / (np.max(np.abs(x)) + 1e-9) * 0.89 * 10 ** (gain_db / 20.0)
        if sustain:
            x = x[:int((loop_at + loop_len + 0.5) * SR)]
            y, ls, le = make_loop(x, f0, loop_at, loop_len)
            # the loop at the sound's level, not the attack's
            write(os.path.join(folder, f'{name}_{note_name(n)}.wav'), y, n, (ls, le))
            total += len(y)
        else:
            y = fade_out(x[:int(length * SR)].copy(), min(0.35, length * 0.3))
            write(os.path.join(folder, f'{name}_{note_name(n)}.wav'), y, n)
            total += len(y)
    if report is not None:
        report.append((name, len(keep), total / SR, note_name(keep[0]), note_name(keep[-1])))


def kit(out, name, mapping, report=None):
    """mapping: [(source file, new name)]: one-shots, as they are (resampled, mono, trimmed)"""
    folder = os.path.join(out, name)
    os.makedirs(folder, exist_ok=True)
    total = 0
    for src, nm in mapping:
        x = read(src)
        x = x[onset(x, -50.0):]
        x = x / (np.max(np.abs(x)) + 1e-9) * 0.95
        tail = np.where(np.abs(x) > 10 ** (-60 / 20.0))[0]
        x = x[:tail[-1] + 1] if len(tail) else x
        x = fade_out(x, min(0.02, len(x) / SR * 0.2))
        write(os.path.join(folder, nm + '.wav'), x)
        total += len(x)
    if report is not None:
        report.append((name, len(mapping), total / SR, '', ''))


def main():
    ap = argparse.ArgumentParser()
    for k in ('vsco', 'vcsl', 'flyfish', 'manta', 'daurade', 'snapper'):
        ap.add_argument('--' + k, required=True)
    ap.add_argument('--out', default='pack')
    a = ap.parse_args()
    out = os.path.join(a.out, 'Overfall Pack')
    if os.path.isdir(out):
        for d in os.listdir(out):
            p = os.path.join(out, d)
            if os.path.isdir(p):
                shutil.rmtree(p)
    os.makedirs(out, exist_ok=True)
    V, C = a.vsco, a.vcsl
    rep = []
    G = lambda *p: glob.glob(os.path.join(*p, '*.wav'))
    # the pianos: struck, no loop, the note dies away
    instrument(out, 'STEINWAY', G(a.flyfish, 'assets', 'samples-steinway'), 0, ['v12'], False, 3.0, step=6, report=rep)
    instrument(out, 'UPRIGHT', G(C, 'Chordophones', 'Zithers', 'Upright Piano, Yamaha', 'Sustains'), 12, ['vl2_rr1', 'vl2', 'vl3'],
               False, 2.4, step=5, report=rep)
    # the sustained ones: a loop each (VSCO and VCSL name middle C "C3": +12)
    instrument(out, 'TRUMPET', G(V, 'Brass', 'Trumpet', 'sus'), 12, ['v3'], True, 0, step=3, hp=120, report=rep)
    instrument(out, 'TROMBONE', G(V, 'Brass', 'Tenor Trombone', 'sus'), 12, ['v3', 'v2'], True, 0, step=4, hp=60, report=rep)
    instrument(out, 'HORN', G(V, 'Brass', 'F Horn', 'sus'), 12, ['v3', 'v2'], True, 0, step=4, hp=50, report=rep)
    instrument(out, 'VIOLINS', G(V, 'Strings', 'Violin Section', 'susVib'), 12, ['v2'], True, 0, step=3, hp=150, loop_at=0.5,
               loop_len=0.7, report=rep)
    instrument(out, 'CELLOS', G(V, 'Strings', 'Cello Section', 'susvib'), 12, ['v3'], True, 0, step=4, hp=50, loop_at=0.5,
               loop_len=0.7, report=rep)
    instrument(out, 'FLUTE', G(V, 'Woodwinds', 'Flute', 'susvib'), 12, ['v1_1'], True, 0, step=4, hp=200, report=rep)
    instrument(out, 'CLARINET', G(V, 'Woodwinds', 'Clarinet', 'susLong'), 12, ['v2'], True, 0, step=4, hp=100, report=rep)
    instrument(out, 'TENOR SAX', G(C, 'Aerophones', 'Reed Aerophones', 'Tenor Saxophone', 'Non-Vibrato'), 12, ['vl3'], True, 0,
               step=4, hp=80, report=rep)
    # plucked
    instrument(out, 'HARP', G(V, 'Strings', 'Harp'), 12, ['mf', 'f', 'mp'], False, 2.2, step=4, report=rep)
    instrument(out, 'UPRIGHT BASS', G(V, 'Strings', 'Solo Contrabass', 'Pizz'), 12, ['v3_rr1', 'v1_rr1'], False, 1.3, step=4,
               report=rep)
    # the kits: every file named for the drum it plays (Overfall's kit loader reads the names)
    D = os.path.join(a.daurade, 'assets', 'samples-cc0', 'DRUMS')
    kit(out, 'CRISP KIT', [(os.path.join(D, '00_kick_punch.wav'), 'kick'), (os.path.join(D, '02_snare.wav'), 'snare'),
                           (os.path.join(D, '03_clap.wav'), 'clap'), (os.path.join(D, '04_hat.wav'), 'hat'),
                           (os.path.join(D, '05_open_hat.wav'), 'open hat')], rep)
    S = os.path.join(a.snapper, 'assets', 'samples-cc0', 'DRUMS')
    kit(out, 'GATED KIT', [(os.path.join(S, '00_kick.wav'), 'kick'), (os.path.join(S, '02_snare.wav'), 'snare'),
                           (os.path.join(S, '03_clap.wav'), 'clap'), (os.path.join(S, '04_hat.wav'), 'hat'),
                           (os.path.join(S, '05_open_hat.wav'), 'open hat'), (os.path.join(S, '07_tom_hi.wav'), 'tom hi'),
                           (os.path.join(S, '09_tom_lo.wav'), 'tom lo'), (os.path.join(S, '11_box_rim.wav'), 'rim')], rep)
    kit(out, 'BOX KIT', [(os.path.join(S, '10_box_kick.wav'), 'kick'), (os.path.join(S, '11_box_rim.wav'), 'rim'),
                         (os.path.join(S, '12_box_hat.wav'), 'hat'), (os.path.join(S, '01_kick_round.wav'), 'tom lo round')], rep)
    M = os.path.join(a.manta, 'assets', 'samples-cc0', 'DRUMS')
    kit(out, 'LATIN PERC', [(os.path.join(M, '27_kick.wav'), 'kick'), (os.path.join(M, '07_timbal_hi.wav'), 'snare timbal'),
                            (os.path.join(M, '04_bongo_hi.wav'), 'clap bongo'), (os.path.join(M, '20_shaker_fwd_air.wav'), 'hat shaker'),
                            (os.path.join(M, '11_bell_mambo_air.wav'), 'open bell'), (os.path.join(M, '01_conga_open.wav'), 'tom conga'),
                            (os.path.join(M, '03_tumba.wav'), 'tom lo tumba'), (os.path.join(M, '16_clave_air.wav'), 'rim clave'),
                            (os.path.join(M, '18_guiro_short_air.wav'), 'shaker guiro')], rep)
    total = 0.0
    for r in rep:
        print(f'{r[0]:14s} {r[1]:3d} files {r[2]:6.1f} s  {r[3]}..{r[4]}')
        total += r[2]
    print(f'all: {total:.1f} s, {total * SR * 2 / 1e6:.1f} MB')


if __name__ == '__main__':
    main()
