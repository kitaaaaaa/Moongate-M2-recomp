# export_songs.py (run in work/songs): cut raw/r_10_XX.wav into bgm/vo_song_XX.wav from the song-pointer log raw/r_10_XX.txt (SD_WATCH=3004)
#   start: first sample the pointer (sound RAM 0x3004) points into the sound ROM (0x600000-0x67FFFF)
#   looping song: end = sample of the first backward jump (one full pass); loop start = first sample the pointer held
#     the jump's target; both written to a 'smpl' chunk (loop end inclusive = end - 1)
#   one-shot song: end = the sample after the last one that differs from the settled output (constant -2, -2)
import os, sys, struct, wave, numpy as np
os.makedirs('bgm', exist_ok=True)
rows = []
for n in range(0x23):
    tag = '%02x' % n
    ev = [(int(p[1]), int(p[2], 16)) for p in (l.split() for l in open('raw/r_10_%s.txt' % tag)) if p and p[0] == 'w']
    rom = [(s, v) for s, v in ev if 0x600000 <= v < 0x680000]
    S = rom[0][0]
    # the loop jump: the first backward jump to an address the pointer already held (song 0x19 jumps back from its
    # intro data to a body that has not played yet; that is not a loop)
    jump, seen = None, set()
    for (p, pv), (s_, v) in zip(rom, rom[1:]):
        seen.add(pv)
        if v < pv and v in seen: jump = (s_, v); break
    w = wave.open('raw/r_10_%s.wav' % tag)
    a = np.frombuffer(w.readframes(w.getnframes()), dtype='<i2').reshape(-1, 2)
    if jump:
        E = jump[0]
        L = next(s for s, v in rom if v == jump[1])
        nxt = [s_ for (p, pv), (s_, v) in zip(rom, rom[1:]) if v < pv and s_ > E and v == jump[1]][:3]
        kind = 'loop'
    else:
        # after the song the output settles to a constant (-2, -2: the mix's DC offset); end after the last other sample
        nz = np.nonzero(np.any(a[S:] != a[-1], axis=1))[0]
        E = S + int(nz[-1]) + 1
        L = None; nxt = []
        kind = 'once'
        if E >= len(a) - 44100: kind = 'once (not silent by 600 s)'
    seg = a[S:E].tobytes()
    data = struct.pack('<4sI', b'data', len(seg)) + seg
    fmt = struct.pack('<4sIHHIIHH', b'fmt ', 16, 1, 2, 44100, 44100 * 4, 4, 16)
    smpl = b''
    if L is not None:
        smpl = struct.pack('<4sI9I', b'smpl', 36 + 24, 0, 0, 22676, 60, 0, 0, 0, 1, 0) + struct.pack('<6I', 0, 0, L - S, E - S - 1, 0, 0)
    body = b'WAVE' + fmt + data + smpl
    open('bgm/vo_song_%s.wav' % tag, 'wb').write(b'RIFF' + struct.pack('<I', len(body)) + body)
    loops = [b - a_ for a_, b in zip([E] + nxt, nxt)]
    rows.append((tag, kind, S, E, L, loops, len(seg) // 4))
    print('%s %-5s start %d end %d loopstart %s  length %.3f s%s' % (tag, kind, S, E, L, (E - S) / 44100,
          '  loop %.3f s (later passes %s samples, first %d)' % ((E - L) / 44100, loops, E - L) if L is not None else ''))
