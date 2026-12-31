"""Write a new song into a GBT Player .mod, keeping its header and instruments.

usage: python3 make_song.py <in.mod> <out.mod>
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
SEMI = {'C': 0, 'C#': 1, 'D': 2, 'D#': 3, 'E': 4, 'F': 5, 'F#': 6, 'G': 7,
        'G#': 8, 'A': 9, 'A#': 10, 'B': 11}


def n(name):
    """'A2' -> table index."""
    return SEMI[name[:-1]] + 12 * int(name[-1])


LEAD, ARP, BASS, DRUM = 0, 1, 2, 3
PULSE50, PULSE25, PULSE12 = 2, 1, 4
WAVE_SAW = 13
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


# ── chords ────────────────────────────────────────────────────────────────
CHORDS = {  # root (octave 1 for the bass), chord tones above the root
    'Am': ('A1', (0, 3, 7, 12)), 'F': ('F1', (0, 4, 7, 12)),
    'C': ('C1', (0, 4, 7, 12)), 'G': ('G1', (0, 4, 7, 12)),
    'Em': ('E1', (0, 3, 7, 12)), 'Dm': ('D1', (0, 3, 7, 12)),
    'E': ('E1', (0, 4, 7, 12)),
}


def arps(pat, chords, vol=0x18, every=2):
    for bar, ch in enumerate(chords):
        root, tones = CHORDS[ch]
        r = n(root) + 12          # one octave above the bass
        for i, row in enumerate(range(0, 16, every)):
            note = r + tones[i % 4]
            put(pat, bar * 16 + row, ARP, note, PULSE25, 0xC, vol)


def bass(pat, chords, busy=True):
    for bar, ch in enumerate(chords):
        r = n(CHORDS[ch][0])
        steps = ([(0, r), (6, r), (8, r + 12), (12, r), (14, r + 7)] if busy
                 else [(0, r), (8, r)])
        for row, note in steps:
            put(pat, bar * 16 + row, BASS, note, WAVE_SAW, 0xC, 0x40)


def drums(pat, style):
    for bar in range(4):
        b = bar * 16
        if style == 'intro':
            hits = {0: 'k', 8: 'k', 4: 'h', 12: 'h'}
        elif style == 'half':
            hits = {0: 'k', 8: 's', 4: 'h', 12: 'h', 14: 'h'}
        else:
            hits = {0: 'k', 8: 'k', 11: 'k', 4: 's', 12: 's',
                    2: 'h', 6: 'h', 10: 'h', 14: 'h'}
        if style == 'fill' and bar == 3:
            hits.update({12: 's', 13: 's', 14: 's', 15: 's'})
        for row, h in hits.items():
            if h == 'k':
                put(pat, b + row, DRUM, n('C2'), KICK, 0xE, 0xC2)
            elif h == 's':
                put(pat, b + row, DRUM, n('C2'), NOISE_H, 0xE, 0xC3)
            else:
                put(pat, b + row, DRUM, n('B1'), NOISE_H, 0xE, 0xC1)


def melody(pat, notes, vol=0x30):
    """notes: (bar, row, name) or (bar, row, None) for a rest."""
    for bar, row, name in notes:
        if name is None:
            put(pat, bar * 16 + row, LEAD, None, 0, 0xC, 0x00)
        else:
            put(pat, bar * 16 + row, LEAD, n(name), PULSE50, 0xC, vol)


# ── the song ──────────────────────────────────────────────────────────────
def intro():
    p = empty()
    ch = ['Am', 'Am', 'F', 'G']
    arps(p, ch, vol=0x14)
    bass(p, ch, busy=False)
    drums(p, 'intro')
    melody(p, [(3, 8, 'G2'), (3, 10, 'A2'), (3, 12, 'B2'), (3, 14, 'D3')])
    put(p, 0, LEAD, None, 0, 0xF, 0x06)  # speed 6 (the lead is silent here)
    return p


VERSE_CH = ['Am', 'F', 'C', 'G']
VERSE = [
    (0, 0, 'E2'), (0, 4, 'A2'), (0, 6, 'C3'), (0, 8, 'B2'), (0, 12, 'A2'),
    (0, 15, None),
    (1, 0, 'C3'), (1, 6, 'A2'), (1, 8, 'F2'), (1, 12, 'A2'), (1, 15, None),
    (2, 0, 'G2'), (2, 4, 'E2'), (2, 6, 'G2'), (2, 8, 'C3'), (2, 12, 'E3'),
    (3, 0, 'D3'), (3, 6, 'B2'), (3, 8, 'G2'), (3, 12, None), (3, 14, 'D3'),
]

CHORUS_CH = ['F', 'G', 'Em', 'Am']
CHORUS = [
    (0, 0, 'C3'), (0, 4, 'F3'), (0, 8, 'A3'), (0, 12, 'G3'), (0, 14, 'F3'),
    (1, 0, 'G3'), (1, 6, 'D3'), (1, 8, 'B2'), (1, 12, 'D3'),
    (2, 0, 'E3'), (2, 4, 'G3'), (2, 8, 'B3'), (2, 12, 'A3'), (2, 14, 'G3'),
    (3, 0, 'A3'), (3, 8, 'E3'), (3, 12, 'C3'), (3, 14, 'A2'),
]

BRIDGE_CH = ['Dm', 'Em', 'F', 'E']
BRIDGE = [
    (0, 0, 'F3'), (0, 4, 'E3'), (0, 8, 'D3'), (0, 12, 'A2'),
    (1, 0, 'G3'), (1, 4, 'E3'), (1, 8, 'B2'), (1, 12, 'E3'),
    (2, 0, 'A3'), (2, 4, 'G3'), (2, 8, 'F3'), (2, 12, 'C3'),
    (3, 0, 'G#3'), (3, 8, 'B3'), (3, 12, 'E3'), (3, 14, 'G#3'),
]


def section(chords, notes, drum_style, lead_vol=0x30):
    p = empty()
    arps(p, chords)
    bass(p, chords, busy=drum_style != 'half')
    drums(p, drum_style)
    melody(p, notes, lead_vol)
    return p


def main(src, dst):
    d = open(src, 'rb').read()
    order_len = d[950]
    old_pats = max(d[952:952 + 128]) + 1
    samples = d[1084 + old_pats * 1024:]

    pats = [
        intro(),                                        # 0
        section(VERSE_CH, VERSE, 'beat'),               # 1
        section(CHORUS_CH, CHORUS, 'beat', 0x38),       # 2
        section(BRIDGE_CH, BRIDGE, 'half'),             # 3
        section(CHORUS_CH, CHORUS, 'fill', 0x38),       # 4: last chorus
    ]
    # No jump at the end: the song finishes, and the game's playlist
    # (src/sounds/Sounds.c) moves on to the next song.
    order = [0, 1, 2, 1, 2, 3, 4]

    head = bytearray(d[:1084])
    head[0:20] = b'new song'.ljust(20, b'\0')
    head[950] = len(order)
    head[951] = 0
    head[952:1080] = bytes(order).ljust(128, b'\0')
    body = b''.join(cell_bytes(c) for p in pats for row in p for c in row)
    open(dst, 'wb').write(bytes(head) + body + samples)
    print(f'{dst}: {len(pats)} patterns, order {order} (was {order_len} long)')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
