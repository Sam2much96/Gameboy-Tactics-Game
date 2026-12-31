#ifndef DIALOGUE_DIALOG_H
#define DIALOGUE_DIALOG_H

/* ── The story: Dialogue/Dialog.ink, played line by line ─────────────────────
   The Makefile converts Dialog.ink into dialog_data.c / dialog_data.h
   (Dialogue/ink2c.py) on every build where it changed, so edit the .ink.
   This reader works like the Godot game's (scripts/core/ink_story.gd):

       dialog_set_var(DIALOG_VAR_PLAYER_NAME, name);   // optional
       dialog_start(DIALOG_KNOT_INTRO);
       while ((kind = dialog_next(line, sizeof line, &tag)) != DIALOG_END) {
           if (kind == DIALOG_TEXT) show(line);           // {vars} filled in
           else if (tag == DIALOG_TAG_ASK_NAME) ask_name();
       }

   Knots, tags and variables are DIALOG_KNOT_*, DIALOG_TAG_* and
   DIALOG_VAR_* in dialog_data.h, named after the .ink in capitals
   (water_map -> DIALOG_KNOT_WATER_MAP).  The text and this code are in ROM
   bank DIALOG_BANK; the functions are BANKED, so any bank can call them.
   Strings passed in (a variable's value, a knot name, `out`) must be in RAM
   or bank 0, since bank 3 is mapped while they're read. */

#include <stdint.h>
#include "dialog_data.h"

#ifdef __SDCC
#include <gb/gb.h>       /* BANKED */
#else                    /* built on a computer, e.g. to test the story */
#define BANKED
#endif

#define DIALOG_END  0u   /* the knot has ended            */
#define DIALOG_TEXT 1u   /* `out` holds the next line      */
#define DIALOG_TAG  2u   /* *tag holds a DIALOG_TAG_* value */

#define DIALOG_NO_KNOT 0xFFu

/* Start playing `knot` (DIALOG_KNOT_*) from its first line. */
void dialog_start(uint8_t knot) BANKED;

/* The knot called `name` (as written in the .ink, e.g. "water_map"), or
   DIALOG_NO_KNOT. */
uint8_t dialog_find_knot(const char *name) BANKED;

/* The next step: DIALOG_TEXT with the line (variables filled in, cut to
   size - 1 characters) in `out`; DIALOG_TAG with the tag in *tag; or
   DIALOG_END.  Diverts (-> knot) are followed on the way. */
uint8_t dialog_next(char *out, uint8_t size, uint8_t *tag) BANKED;

/* Give a variable a value; until then it has its VAR value from the .ink.
   The text isn't copied, so keep it in RAM while it's used. */
void dialog_set_var(uint8_t var, const char *value) BANKED;

#endif /* DIALOGUE_DIALOG_H */
