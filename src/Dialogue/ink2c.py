#!/usr/bin/env python3
"""Convert the game's ink story (Dialogue/Dialog.ink) into C data.

    python3 Dialogue/ink2c.py Dialogue/Dialog.ink Dialogue/dialog_data.c

writes dialog_data.c and dialog_data.h next to each other.  The Makefile runs
it whenever Dialog.ink (or this script) changes, so edit the .ink, not the
generated files.  Dialogue/dialog.c reads the data (see dialog.h).

It reads the same part of ink as the Godot game's reader
(godot-tactics/scripts/core/ink_story.gd):

  === knot_name ===     starts a knot
  a plain line          one line of narration; {name} is a variable
  VAR name = "value"    a variable and its starting value (or a number)
  # name                a tag on its own line: a command for the game
  -> knot_name          continue in another knot; -> END or -> DONE ends
  // ...                a comment line; blank lines are ignored

Lines before the first knot belong to the root knot (DIALOG_KNOT_ROOT),
which is where the story starts (here it diverts to the intro).

Unlike the Godot reader, a {name} that isn't declared with VAR, or a divert
to a knot that doesn't exist, stops the conversion with an error, so a typo
in the .ink is caught at build time.
"""
import re
import sys

BANK = 3            # the ROM bank the text goes in (bank 0 is nearly full)
END_TARGETS = ('END', 'DONE')

# Byte codes inside the encoded lines (never 0, which ends a C string).
OP_VAR, OP_TAG, OP_DIVERT, OP_END = 1, 2, 3, 4


class InkError(Exception):
    pass


def c_ident(name):
    ident = re.sub(r'\W', '_', name).upper()
    return ident if ident else 'ROOT'


def parse(source):
    """-> (knots: {name: [(line_no, text)]}, variables: {name: str})."""
    knots = {'': []}
    variables = {}
    knot = ''
    for no, raw in enumerate(source.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith('//'):
            continue
        if line.startswith('=='):
            knot = line.replace('=', '').strip()
            if not knot:
                raise InkError(f'line {no}: a knot needs a name')
            if knot in knots:
                raise InkError(f'line {no}: knot {knot} appears twice')
            knots[knot] = []
        elif line.startswith('VAR '):
            name, eq, value = line[4:].partition('=')
            name, value = name.strip(), value.strip()
            if not eq or not re.fullmatch(r'\w+', name):
                raise InkError(f'line {no}: expected VAR name = value')
            if len(value) >= 2 and value[0] == value[-1] == '"':
                value = value[1:-1]
            variables[name] = value
        else:
            knots[knot].append((no, line))
    return knots, variables


def c_bytes(data):
    """bytes -> the inside of a C string literal (3-digit octal escapes for
    anything that isn't plain printable ASCII, so nothing runs together)."""
    out = []
    for b in data:
        c = chr(b)
        if c in '"\\':
            out.append('\\' + c)
        elif 0x20 <= b < 0x7F:
            out.append(c)
        else:
            out.append(f'\\{b:03o}')
    return ''.join(out)


def encode(knots, variables):
    """-> (knot names in order, tags in order, encoded lines, first line of
    each knot)."""
    names = list(knots)
    knot_index = {k: i for i, k in enumerate(names)}
    var_index = {v: i for i, v in enumerate(variables)}
    tags = []
    lines, first = [], []
    for knot in names:
        first.append(len(lines))
        for no, text in knots[knot]:
            if text.startswith('->'):
                target = text[2:].strip()
                if target in END_TARGETS:
                    lines.append((no, bytes([OP_END])))
                elif target in knot_index:
                    lines.append((no, bytes([OP_DIVERT, knot_index[target] + 1])))
                else:
                    raise InkError(f'line {no}: -> {target}: there is no knot '
                                   f'called {target}')
            elif text.startswith('#'):
                tag = text[1:].strip()
                if tag not in tags:
                    tags.append(tag)
                lines.append((no, bytes([OP_TAG, tags.index(tag) + 1])))
            else:
                out = bytearray()
                pos = 0
                for m in re.finditer(r'\{(\w+)\}', text):
                    out += text[pos:m.start()].encode('ascii', 'strict')
                    if m.group(1) not in var_index:
                        raise InkError(f'line {no}: {{{m.group(1)}}} is not '
                                       f'declared with VAR')
                    out += bytes([OP_VAR, var_index[m.group(1)] + 1])
                    pos = m.end()
                try:
                    out += text[pos:].encode('ascii', 'strict')
                except UnicodeEncodeError:
                    raise InkError(f'line {no}: only plain ASCII text can be '
                                   f'shown on the Game Boy: {text!r}')
                lines.append((no, bytes(out)))
    first.append(len(lines))
    if len(names) > 255 or len(tags) > 254 or len(variables) > 254:
        raise InkError('too many knots, tags or variables')
    return names, tags, lines, first


def write(src_path, c_path, h_path):
    with open(src_path, encoding='utf-8') as f:
        knots, variables = parse(f.read())
    names, tags, lines, first = encode(knots, variables)
    h_name = h_path.replace('\\', '/').split('/')[-1]
    src_name = src_path.replace('\\', '/').split('/')[-1]
    note = (f'/* Generated by Dialogue/ink2c.py from {src_name} - do not '
            f'edit; edit {src_name} and rebuild. */\n')

    h = [note, '#ifndef DIALOG_DATA_H', '#define DIALOG_DATA_H', '',
         '#include <stdint.h>', '',
         f'#define DIALOG_BANK {BANK}u   /* the ROM bank the data is in */', '',
         '/* Knots: dialog_start(DIALOG_KNOT_...). */']
    for i, k in enumerate(names):
        h.append(f'#define DIALOG_KNOT_{c_ident(k)} {i}u'
                 + ('   /* lines before the first knot: the start */' if k == '' else ''))
    h += [f'#define DIALOG_KNOT_COUNT {len(names)}u', '',
          '/* Tags (# name lines), returned by dialog_next(). */']
    for i, t in enumerate(tags):
        h.append(f'#define DIALOG_TAG_{c_ident(t)} {i}u')
    h += [f'#define DIALOG_TAG_COUNT {len(tags)}u', '',
          '/* Variables (VAR lines): dialog_set_var(DIALOG_VAR_..., "text"). */']
    for i, v in enumerate(variables):
        h.append(f'#define DIALOG_VAR_{c_ident(v)} {i}u')
    h += [f'#define DIALOG_VAR_COUNT {len(variables)}u', '',
          '/* How a line is encoded: plain text, where byte DIALOG_OP_VAR is',
          '   followed by (variable + 1); or a line that is only DIALOG_OP_TAG,',
          '   (tag + 1); DIALOG_OP_DIVERT, (knot + 1); or DIALOG_OP_END. */',
          f'#define DIALOG_OP_VAR    {OP_VAR}u',
          f'#define DIALOG_OP_TAG    {OP_TAG}u',
          f'#define DIALOG_OP_DIVERT {OP_DIVERT}u',
          f'#define DIALOG_OP_END    {OP_END}u', '',
          '/* All in ROM bank DIALOG_BANK: map it before reading them. */',
          'extern const char *const DIALOG_LINES[];',
          'extern const uint16_t DIALOG_KNOT_FIRST[];   /* per knot, then the total */',
          'extern const char *const DIALOG_KNOT_NAMES[];',
          'extern const char *const DIALOG_VAR_DEFAULTS[];', '',
          '#endif /* DIALOG_DATA_H */', '']

    c = [note, '#ifdef __SDCC', f'#pragma bank {BANK}', '#endif', '',
         f'#include "{h_name}"', '']
    for i, (no, data) in enumerate(lines):
        c.append(f'static const char L{i}[] = "{c_bytes(data)}";'
                 f'   /* line {no} */')
    c += ['', 'const char *const DIALOG_LINES[] = {']
    c += [f'    L{i},' for i in range(len(lines))] or ['    0,']
    c += ['};', '', 'const uint16_t DIALOG_KNOT_FIRST[] = {']
    c += [f'    {n}u,   /* {names[i] if i < len(names) else "end"} */'
          for i, n in enumerate(first)]
    c += ['};', '', 'const char *const DIALOG_KNOT_NAMES[] = {']
    c += [f'    "{c_bytes(k.encode("ascii"))}",' for k in names]
    c += ['};', '', 'const char *const DIALOG_VAR_DEFAULTS[] = {']
    c += [f'    "{c_bytes(v.encode("ascii"))}",' for v in variables.values()] or ['    0,']
    c += ['};', '']

    with open(h_path, 'w') as f:
        f.write('\n'.join(h))
    with open(c_path, 'w') as f:
        f.write('\n'.join(c))
    print(f'{src_path}: {len(names)} knots, {len(lines)} lines, '
          f'{len(tags)} tags, {len(variables)} variables -> {c_path}')


def main(argv):
    if len(argv) != 3 or not argv[2].endswith('.c'):
        sys.exit('usage: ink2c.py <story.ink> <out.c>   (also writes <out.h>)')
    try:
        write(argv[1], argv[2], argv[2][:-2] + '.h')
    except (InkError, OSError) as e:
        sys.exit(f'{argv[1]}: error: {e}')


if __name__ == '__main__':
    main(sys.argv)
