/* Plays the story converted from Dialog.ink; see dialog.h.  Lives in the
   same ROM bank as the text (DIALOG_BANK, 3), so it reads it directly; its
   functions are BANKED, so any bank can call them. */

#ifdef __SDCC
#pragma bank 3
#endif

#include "dialog.h"

static uint16_t pos, end;   /* the next line, and the end of the knot */
static const char *vars[DIALOG_VAR_COUNT ? DIALOG_VAR_COUNT : 1u];

static void goto_knot(uint8_t knot)
{
    if (knot >= DIALOG_KNOT_COUNT) { pos = end = 0u; return; }
    pos = DIALOG_KNOT_FIRST[knot];
    end = DIALOG_KNOT_FIRST[knot + 1u];
}

void dialog_start(uint8_t knot) BANKED
{
    goto_knot(knot);
}

uint8_t dialog_find_knot(const char *name) BANKED
{
    uint8_t k, found = DIALOG_NO_KNOT;
    const char *a, *b;
    for (k = 0u; k < DIALOG_KNOT_COUNT; k++) {
        a = DIALOG_KNOT_NAMES[k];
        b = name;
        while (*a && *a == *b) { a++; b++; }
        if (*a == *b) { found = k; break; }
    }
    return found;
}

void dialog_set_var(uint8_t var, const char *value) BANKED
{
    if (var < DIALOG_VAR_COUNT) vars[var] = value;
}

/* Copy line `l` into out, filling in variables. */
static void fill(char *out, uint8_t size, const char *l)
{
    uint8_t n = 0u, v;
    const char *s;
    while (*l && n + 1u < size) {
        if ((uint8_t)*l == DIALOG_OP_VAR) {
            v = (uint8_t)l[1] - 1u;
            l += 2;
            s = (v < DIALOG_VAR_COUNT && vars[v]) ? vars[v]
                                                  : DIALOG_VAR_DEFAULTS[v];
            while (*s && n + 1u < size) out[n++] = *s++;
        } else {
            out[n++] = *l++;
        }
    }
    out[n] = 0;
}

uint8_t dialog_next(char *out, uint8_t size, uint8_t *tag) BANKED
{
    uint8_t result = DIALOG_END, op;
    const char *l;
    while (pos < end) {
        l  = DIALOG_LINES[pos++];
        op = (uint8_t)l[0];
        if (op == DIALOG_OP_END) {
            pos = end;
        } else if (op == DIALOG_OP_DIVERT) {
            goto_knot((uint8_t)l[1] - 1u);
        } else if (op == DIALOG_OP_TAG) {
            if (tag) *tag = (uint8_t)l[1] - 1u;
            result = DIALOG_TAG;
            break;
        } else {
            if (size) fill(out, size, l);
            result = DIALOG_TEXT;
            break;
        }
    }
    return result;
}
