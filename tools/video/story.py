# the story's events (emulator time, s): [t, kind, id, value]  kind 'b' button press, 'e' encoder
EV = []
OFF = 4.0                                       # (THE DEMO a little longer first)
W = 2.5                                         # (after STOP: the tails die away before the master comes back)
def w(t): return t + OFF + (W if t >= 34.3 else 0.0)
def b(t, i): EV.append((round(w(t), 3), 'b', i, 0))
def e(t, i, v=1): EV.append((round(w(t), 3), 'e', i, v))
DATA, PUSH = 6, 24
e(8.0, DATA); e(8.6, DATA)                      # DRUMS, BASS
b(9.6, PUSH)                                    # its pages: TRACK
e(11.6, DATA)                                   # OSC
for k in range(20): e(12.4 + k * 0.1, 2)        # knob 3: BLEND
b(15.2, 14)                                     # K5: FX
b(16.2, 0)                                      # F1 ADD
e(17.0, DATA); b(17.6, PUSH)                    # DRIVE
for k in range(20): e(18.4 + k * 0.1, 0)        # knob 1
b(21.0, 0); e(21.6, DATA); e(21.9, DATA); e(22.2, DATA); b(23.0, PUSH)   # CHORUS
for k in range(30): e(23.8 + k * 0.05, 0)       # knob 1: the chorus's MIX
b(26.2, 17)                                     # HOME
e(27.0, DATA, -1); e(27.4, DATA, -1)            # GROOVE
for k in range(120): e(28.2 + k * 0.042, 0, -1) # knob 1: the master, fading out
b(33.8, 22)                                     # STOP
for k in range(120): e(34.3 + k * 0.005, 0, 1)  # (the master back, in silence)
b(35.6, 17); b(36.4, 17); b(37.2, 17); b(38.0, 17)   # HOME's round: controls, scopes, mixer, MENU
b(39.0, PUSH)                                   # THE START PAGE
for k in range(4): e(40.0 + k * 0.3, DATA)      # GENERATE A GROOVE STEP BY STEP
b(41.4, PUSH)
for k in range(27): e(42.0 + k * 0.1, DATA)     # the STYLE list down to SCI-FI
b(45.3, PUSH); b(46.5, PUSH); b(47.7, PUSH); b(48.9, PUSH)   # TEMPO, TRACKS, CHORDS, DONE
b(50.0, PUSH); b(50.4, PUSH)                    # BUILD IT
b(52.0, 5)                                      # F6: DONE (its name as it comes)
b(53.5, 23)                                     # PLAY
LOGO = 67.5 + OFF + W - 4.0                                     # the logo takes over (10 s after PLAY)
END = 72.0 + W
def script(shots):
    st = []
    for t, k, i, v in EV:
        if k == 'b': st += [{"t": t, "ev": [3, i, 1, 0]}, {"t": round(t + 0.06, 3), "ev": [3, i, 0, 0]}]
        else: st.append({"t": t, "ev": [4, i, 0, v]})
    st += [{"t": round(t, 3), "shot": n} for t, n in shots]
    st.sort(key=lambda s: s["t"])
    return {"seconds": END, "store": "st", "steps": st}
