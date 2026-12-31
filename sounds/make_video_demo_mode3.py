"""Write a fantasy / military campaign march into a GBT Player .mod.

It takes the header and the Game Boy instruments from an existing GBT .mod
(video_demo.mod) and writes new patterns:

    python3 make_video_demo_mode3.py video_demo.mod video_demo_mode3.mod

Channels: 1 lead (pulse), 2 brass stabs / arpeggios (pulse), 3 bass (wave),
4 drums (noise).  D minor, speed 7 (about 130 BPM, 4 rows a beat).
"""
import sys

# mod2gbt's period table: index 0 = C, octave 0 ... 6 octaves.
PERIODS = [
    1712, 1616, 1524, 1440, 1356, 1280, 1208, 1140, 1076, 1016, 960, 907,
    856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453,
    428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226,
    214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113,
    107, 101, 95, 90, 85, 80, 76, 71, 67, 63, 60, 57,
    53, 50, 47, 45, 42, 40, 38, 36, 34, 32, 30, 28,
]
SEMI = {'C': 0, 'C#': 1, 'D': 2, 'D#': 3, 'Eb': 3, 'E': 4, 'F': 5,
        'F#': 6, 'G': 7, 'G#': 8, 'A': 9, 'A#': 10, 'Bb': 10, 'B': 11}


def n(name):
    """'Bb2' -> period-table index."""
    return SEMI[name[:-1]] + 12 * int(name[-1])


LEAD, HARM, BASS, DRUM = 0, 1, 2, 3
PULSE25, PULSE50, PULSE75, PULSE12 = 1, 2, 3, 4
WAVE_SAW, WAVE_SQUARE = 13, 14
KICK, NOISE_H = 16, 28
ROWS = 64


def empty():
    return [[None] * 4 for _ in range(ROWS)]


def put(pat, row, ch, note=None, sample=0, fx=0, arg=0):
    pat[row][ch] = (note, sample, fx, arg)


def cell_bytes(c):
    if c is None:
        return b'\0\0\0\0'
    note, s, fx, arg = c
    per = PERIODS[note] if note is not None else 0
    return bytes([(s & 0xF0) | (per >> 8), per & 0xFF,
                  ((s & 0x0F) << 4) | fx, arg])


# Root of each chord in the bass octave, and its tones above the root.
MINOR, MAJOR = (0, 3, 7, 12), (0, 4, 7, 12)
CHORDS = {
    'Dm': ('D1', MINOR), 'C': ('C1', MAJOR), 'Bb': ('Bb0', MAJOR),
    'A': ('A0', MAJOR), 'Gm': ('G0', MINOR), 'F': ('F1', MAJOR),
}


# ── parts ─────────────────────────────────────────────────────────────────
def stabs(pat, chords, vol=0x20):
    """Brass-like chord stabs on each beat: root, fifth, third, octave."""
    for bar, ch in enumerate(chords):
        root, tones = CHORDS[ch]
        r = n(root) + 12
        for i, row in enumerate((0, 4, 8, 12)):
            put(pat, bar * 16 + row, HARM, r + tones[(0, 2, 1, 3)[i]],
                PULSE75, 0xC, vol)
            put(pat, bar * 16 + row + 2, HARM, None, 0, 0xC, 0x00)


def arps(pat, chords, vol=0x18):
    """Fast arpeggios, every other row."""
    for bar, ch in enumerate(chords):
        root, tones = CHORDS[ch]
        r = n(root) + 12
        for i, row in enumerate(range(0, 16, 2)):
            put(pat, bar * 16 + row, HARM, r + tones[i % 4], PULSE25, 0xC, vol)


def bass(pat, chords, style):
    for bar, ch in enumerate(chords):
        r = n(CHORDS[ch][0])
        if style == 'march':      # oom-pah: root, fifth
            steps = [(0, r), (4, r + 7), (8, r), (12, r + 7)]
        elif style == 'drive':    # eighth notes, octave jump
            steps = [(row, r + (12 if row % 4 == 2 else 0))
                     for row in range(0, 16, 2)]
        elif style == 'pedal':
            steps = [(0, r), (8, r)]
        else:                     # 'long'
            steps = [(0, r)]
        for row, note in steps:
            put(pat, bar * 16 + row, BASS, note, WAVE_SQUARE, 0xC, 0x40)


def kick(pat, row):
    put(pat, row, DRUM, n('C2'), KICK, 0xE, 0xC2)


def snare(pat, row, cut=0xC3):
    put(pat, row, DRUM, n('C2'), NOISE_H, 0xE, cut)


def drums(pat, style):
    for bar in range(4):
        b = bar * 16
        if style == 'roll':           # a snare roll that speeds up
            rows = (range(0, 16, 4) if bar < 2 else
                    range(0, 16, 2) if bar == 2 else range(16))
            for r in rows:
                snare(pat, b + r, 0xC1)
            continue
        if style == 'march':          # kick on 1 and 3, snare ruffs
            kick(pat, b + 0)
            kick(pat, b + 8)
            for r in (4, 6, 12, 13, 14):
                snare(pat, b + r, 0xC2)
        elif style == 'battle':       # busier, with a roll into each bar
            for r in (0, 3, 8, 10):
                kick(pat, b + r)
            for r in (4, 6, 7, 12, 14, 15):
                snare(pat, b + r, 0xC1 if r in (7, 15) else 0xC2)
        elif style == 'soft':         # distant drum on 1
            kick(pat, b + 0)
            if bar % 2:
                snare(pat, b + 12, 0xC1)


def melody(pat, notes, sample=PULSE50, vol=0x30):
    """notes: (bar, row, name) or (bar, row, None) to stop the note."""
    for bar, row, name in notes:
        if name is None:
            put(pat, bar * 16 + row, LEAD, None, 0, 0xC, 0x00)
        else:
            put(pat, bar * 16 + row, LEAD, n(name), sample, 0xC, vol)


# ── the song ──────────────────────────────────────────────────────────────
# 0  Call to arms: a horn call over a snare roll.
INTRO_CH = ['Dm', 'Dm', 'Bb', 'A']
HORN_CALL = [
    (0, 0, 'D2'), (0, 3, 'D2'), (0, 4, 'A2'), (0, 12, None),
    (1, 0, 'D2'), (1, 3, 'D2'), (1, 4, 'A2'), (1, 8, 'D3'), (1, 14, None),
    (2, 0, 'F3'), (2, 6, 'D3'), (2, 8, 'Bb2'), (2, 14, None),
    (3, 0, 'A2'), (3, 4, 'C#3'), (3, 8, 'E3'), (3, 12, 'A3'),
]

# 1  The march theme: dotted fanfare rhythms.
MARCH_CH = ['Dm', 'C', 'Bb', 'A']
MARCH = [
    (0, 0, 'D3'), (0, 3, 'A2'), (0, 4, 'D3'), (0, 6, 'F3'), (0, 8, 'A3'),
    (0, 12, 'G3'), (0, 14, 'F3'),
    (1, 0, 'E3'), (1, 3, 'C3'), (1, 4, 'E3'), (1, 6, 'G3'), (1, 8, 'E3'),
    (1, 12, 'D3'), (1, 14, 'C3'),
    (2, 0, 'D3'), (2, 3, 'Bb2'), (2, 4, 'D3'), (2, 6, 'F3'), (2, 8, 'D3'),
    (2, 12, 'C3'), (2, 14, 'Bb2'),
    (3, 0, 'A2'), (3, 4, 'C#3'), (3, 8, 'E3'), (3, 12, 'A3'), (3, 15, None),
]

# 2  Second strain: up to G minor and back home.
STRAIN_CH = ['Gm', 'Dm', 'A', 'Dm']
STRAIN = [
    (0, 0, 'G3'), (0, 4, 'A3'), (0, 6, 'Bb3'), (0, 8, 'A3'), (0, 12, 'G3'),
    (1, 0, 'F3'), (1, 4, 'E3'), (1, 6, 'D3'), (1, 8, 'F3'), (1, 12, 'A3'),
    (2, 0, 'E3'), (2, 4, 'C#3'), (2, 6, 'E3'), (2, 8, 'G3'), (2, 12, 'E3'),
    (2, 14, 'C#3'),
    (3, 0, 'D3'), (3, 8, 'A2'), (3, 12, 'D3'), (3, 15, None),
]

# 3  Battle: the heroic major side, driving bass and arpeggios.
BATTLE_CH = ['F', 'C', 'Dm', 'Bb']
BATTLE = [
    (0, 0, 'A3'), (0, 4, 'C4'), (0, 6, 'A3'), (0, 8, 'F3'), (0, 12, 'C3'),
    (0, 14, 'F3'),
    (1, 0, 'G3'), (1, 4, 'E3'), (1, 6, 'G3'), (1, 8, 'C4'), (1, 12, 'G3'),
    (1, 14, 'E3'),
    (2, 0, 'F3'), (2, 2, 'D3'), (2, 4, 'F3'), (2, 6, 'A3'), (2, 8, 'D4'),
    (2, 12, 'A3'), (2, 14, 'F3'),
    (3, 0, 'D4'), (3, 4, 'C4'), (3, 8, 'Bb3'), (3, 12, 'A3'), (3, 14, 'G3'),
]

# 4  Camp at night: a quiet, modal interlude before the battle returns.
CAMP_CH = ['Dm', 'Bb', 'Gm', 'A']
CAMP = [
    (0, 0, 'A3'), (0, 8, 'F3'), (0, 12, 'E3'),
    (1, 0, 'D3'), (1, 8, 'F3'), (1, 12, 'Bb3'),
    (2, 0, 'G3'), (2, 4, 'Bb3'), (2, 8, 'D4'), (2, 12, 'C4'),
    (3, 0, 'C#4'), (3, 8, 'A3'), (3, 12, 'E3'),
]


def intro():
    p = empty()
    melody(p, HORN_CALL, PULSE12, 0x30)
    bass(p, INTRO_CH, 'pedal')
    drums(p, 'roll')
    put(p, 0, HARM, None, 0, 0xF, 0x07)   # speed 7 (channel 2 rests here)
    return p


def section(chords, notes, harm, bass_style, drum_style,
            lead=PULSE50, vol=0x30):
    p = empty()
    melody(p, notes, lead, vol)
    if harm == 'stabs':
        stabs(p, chords)
    elif harm == 'arps':
        arps(p, chords)
    bass(p, chords, bass_style)
    drums(p, drum_style)
    return p


def main(src, dst):
    d = open(src, 'rb').read()
    old_pats = max(d[952:952 + 128]) + 1
    samples = d[1084 + old_pats * 1024:]

    pats = [
        intro(),                                                    # 0
        section(MARCH_CH, MARCH, 'stabs', 'march', 'march'),        # 1
        section(STRAIN_CH, STRAIN, 'stabs', 'march', 'march'),      # 2
        section(BATTLE_CH, BATTLE, 'arps', 'drive', 'battle',
                vol=0x38),                                          # 3
        section(CAMP_CH, CAMP, None, 'long', 'soft', PULSE12,
                0x20),                                              # 4
        section(BATTLE_CH, BATTLE, 'arps', 'drive', 'battle',
                vol=0x38),                                          # 5
    ]
    # No jump at the end: the song finishes, and the game's playlist
    # (src/sounds/Sounds.c) moves on to the next song.
    order = [0, 1, 2, 1, 3, 4, 2, 5]

    head = bytearray(d[:1084])
    head[0:20] = b'campaign march'.ljust(20, b'\0')
    head[950] = len(order)
    head[951] = 0
    head[952:1080] = bytes(order).ljust(128, b'\0')
    body = b''.join(cell_bytes(c) for p in pats for row in p for c in row)
    open(dst, 'wb').write(bytes(head) + body + samples)
    print(f'{dst}: {len(pats)} patterns, order {order}')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
