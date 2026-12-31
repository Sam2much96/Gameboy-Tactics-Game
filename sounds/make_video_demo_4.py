"""Write a slow, grand fantasy title theme into a GBT Player .mod.

An original piece in an orchestral-fantasy style: a choir-like pad, a
brass-like lead and timpani.  It takes the header and the Game Boy
instruments from an existing GBT .mod (video_demo.mod):

    python3 make_video_demo_4.py video_demo.mod video_demo_4.mod

Channels: 1 lead (pulse, "brass"), 2 choir pad / shimmer (pulse),
3 bass (wave), 4 timpani and cymbals (noise).
E minor, speed 8 (about 112 BPM, 4 rows a beat).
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
    """'F#2' -> period-table index."""
    return SEMI[name[:-1]] + 12 * int(name[-1])


LEAD, PAD, BASS, DRUM = 0, 1, 2, 3
PULSE25, PULSE50, PULSE75, PULSE12 = 1, 2, 3, 4
WAVE_SQUARE, WAVE_SINE = 14, 15
TIMPANI, CRASH, NOISE_H = 16, 29, 28
ROWS = 64
SPEED = 8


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


# Root of each chord in the bass octave, its third and fifth above the root.
MINOR, MAJOR = (3, 7), (4, 7)
CHORDS = {
    'Em': ('E1', MINOR), 'C': ('C1', MAJOR), 'G': ('G1', MAJOR),
    'D': ('D1', MAJOR), 'Am': ('A1', MINOR), 'B': ('B0', MAJOR),
    'Bm': ('B0', MINOR),
}


# ── parts ─────────────────────────────────────────────────────────────────
def pad(pat, chords, vol=0x14, shimmer=False, sample=PULSE12):
    """Choir-like held chord tones: the third, then the fifth, each half bar.
    With shimmer, the held note arpeggiates through the triad instead."""
    for bar, ch in enumerate(chords):
        root, (third, fifth) = CHORDS[ch]
        r = n(root) + 24
        b = bar * 16
        if shimmer:
            put(pat, b, PAD, r, sample, 0xC, vol)
            for row in range(1, 16):
                put(pat, b + row, PAD, None, 0, 0x0, (third << 4) | fifth)
        else:
            put(pat, b, PAD, r + third, sample, 0xC, vol)
            put(pat, b + 8, PAD, r + fifth, sample, 0xC, vol)


def swell(pat, chords, levels=(0x08, 0x10, 0x18, 0x20)):
    """Intro pad: one note a bar that swells louder beat by beat."""
    for bar, ch in enumerate(chords):
        root, (third, _) = CHORDS[ch]
        b = bar * 16
        put(pat, b, PAD, n(root) + 24 + third, PULSE12, 0xC, levels[0])
        for i, v in enumerate(levels[1:], 1):
            put(pat, b + i * 4, PAD, None, 0, 0xC, v)


def bass(pat, chords, style='half', wave=WAVE_SQUARE):
    for bar, ch in enumerate(chords):
        r = n(CHORDS[ch][0])
        steps = {
            'whole': [(0, r)],
            'half': [(0, r), (8, r)],
            'march': [(0, r), (4, r + 12), (8, r), (12, r + 7)],
        }[style]
        for row, note in steps:
            put(pat, bar * 16 + row, BASS, note, wave, 0xC, 0x40)


def timpani(pat, row, cut=0xC4):
    put(pat, row, DRUM, n('A1'), TIMPANI, 0xE, cut)


def roll(pat, start, length):
    """Timpani roll: a hit every row."""
    for row in range(start, start + length):
        put(pat, row, DRUM, n('A1'), TIMPANI, 0xE, 0xC2)


def crash(pat, row):
    put(pat, row, DRUM, n('C2'), CRASH, 0xC, 0x30)


def drums(pat, style):
    for bar in range(4):
        b = bar * 16
        if style == 'sparse':
            timpani(pat, b)
            timpani(pat, b + 8)
        elif style == 'march':
            for row in (0, 6, 8, 12, 14):
                timpani(pat, b + row, 0xC3)
            for row in (4, 12):
                put(pat, b + row, DRUM, n('C2'), NOISE_H, 0xE, 0xC3)
    if style != 'none':
        roll(pat, 3 * 16 + 12, 4)


def melody(pat, notes, vol=0x30, sample=PULSE50, shift=0):
    """notes: (bar, row, name) or (bar, row, None) for a rest."""
    for bar, row, name in notes:
        if name is None:
            put(pat, bar * 16 + row, LEAD, None, 0, 0xC, 0x00)
        else:
            put(pat, bar * 16 + row, LEAD, n(name) + shift, sample, 0xC, vol)


# ── the song ──────────────────────────────────────────────────────────────
INTRO_CH = ['Em', 'C', 'Am', 'B']

THEME_CH = ['Em', 'C', 'G', 'D']
THEME = [
    (0, 0, 'E3'), (0, 8, 'B2'), (0, 12, 'E3'),
    (1, 0, 'G3'), (1, 6, 'F#3'), (1, 8, 'E3'), (1, 12, 'C3'),
    (2, 0, 'D3'), (2, 4, 'B2'), (2, 8, 'D3'), (2, 12, 'G3'),
    (3, 0, 'F#3'), (3, 8, 'E3'), (3, 12, 'F#3'),
]

ANSWER_CH = ['Em', 'C', 'Am', 'B']
ANSWER = [
    (0, 0, 'E3'), (0, 8, 'B2'), (0, 12, 'E3'),
    (1, 0, 'G3'), (1, 6, 'A3'), (1, 8, 'B3'), (1, 12, 'C4'),
    (2, 0, 'B3'), (2, 4, 'A3'), (2, 8, 'G3'), (2, 12, 'E3'),
    (3, 0, 'D#3'), (3, 4, 'F#3'), (3, 8, 'B3'),
]

FANFARE_CH = ['C', 'D', 'Bm', 'B']
FANFARE = [
    (0, 0, 'G3'), (0, 3, 'G3'), (0, 4, 'A3'), (0, 8, 'B3'), (0, 12, 'C4'),
    (1, 0, 'A3'), (1, 3, 'A3'), (1, 4, 'B3'), (1, 8, 'C4'), (1, 12, 'D4'),
    (2, 0, 'B3'), (2, 8, 'F#3'), (2, 12, 'D3'),
    (3, 0, 'D#3'), (3, 4, 'F#3'), (3, 8, 'A3'), (3, 12, 'B3'),
]

CLIMAX_CH = ['Em', 'C', 'Am', 'Em']
CLIMAX = ANSWER[:-3] + [(3, 0, 'E3'), (3, 8, 'B2'), (3, 12, 'E3')]

OUTRO_CH = ['C', 'Am', 'B', 'Em']
OUTRO = [
    (0, 0, 'G3'), (0, 8, 'E3'),
    (1, 0, 'C3'), (1, 8, 'E3'),
    (2, 0, 'D#3'), (2, 8, 'F#3'),
    (3, 0, 'E3'),
]


def intro():
    p = empty()
    swell(p, INTRO_CH)
    bass(p, INTRO_CH, 'whole', WAVE_SINE)
    roll(p, 3 * 16 + 8, 8)                  # roll into the theme
    put(p, 0, LEAD, None, 0, 0xF, SPEED)    # the lead is silent here
    return p


def theme():
    p = empty()
    pad(p, THEME_CH)
    bass(p, THEME_CH, 'half')
    drums(p, 'sparse')
    crash(p, 0)
    melody(p, THEME)
    return p


def answer():
    p = empty()
    pad(p, ANSWER_CH)
    bass(p, ANSWER_CH, 'half')
    drums(p, 'sparse')
    melody(p, ANSWER)
    return p


def fanfare():
    p = empty()
    pad(p, FANFARE_CH, vol=0x18, sample=PULSE25)
    bass(p, FANFARE_CH, 'march')
    drums(p, 'march')
    melody(p, FANFARE, 0x38, PULSE75)
    return p


def climax():
    p = empty()
    pad(p, CLIMAX_CH, vol=0x18, shimmer=True, sample=PULSE25)
    bass(p, CLIMAX_CH, 'march')
    drums(p, 'march')
    crash(p, 0)
    melody(p, CLIMAX, 0x3C, PULSE50, shift=12)
    return p


def outro():
    p = empty()
    pad(p, OUTRO_CH, vol=0x10)
    bass(p, OUTRO_CH, 'whole', WAVE_SINE)
    timpani(p, 0)
    roll(p, 2 * 16 + 8, 8)
    timpani(p, 3 * 16, 0xC6)
    melody(p, OUTRO, 0x30)
    # The last chord fades out beat by beat, then everything stops.
    for row, v in ((4, 0x20), (8, 0x14), (12, 0x08)):
        put(p, 3 * 16 + row, LEAD, None, 0, 0xC, v)
    for row, v in ((8, 0x08), (12, 0x00)):
        put(p, 3 * 16 + row, PAD, None, 0, 0xC, v)
    put(p, 3 * 16 + 12, BASS, None, 0, 0xC, 0x00)
    put(p, 63, LEAD, None, 0, 0xC, 0x00)
    return p


def main(src, dst):
    d = open(src, 'rb').read()
    old_pats = max(d[952:952 + 128]) + 1
    samples = d[1084 + old_pats * 1024:]

    pats = [intro(), theme(), answer(), fanfare(), climax(), outro()]
    # No jump at the end: the song finishes, and the game's playlist
    # (src/sounds/Sounds.c) moves on to the next song.
    order = [0, 1, 2, 3, 1, 4, 5]

    head = bytearray(d[:1084])
    head[0:20] = b'title theme'.ljust(20, b'\0')
    head[950] = len(order)
    head[951] = 0
    head[952:1080] = bytes(order).ljust(128, b'\0')
    body = b''.join(cell_bytes(c) for p in pats for row in p for c in row)
    open(dst, 'wb').write(bytes(head) + body + samples)
    print(f'{dst}: {len(pats)} patterns, order {order}')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
