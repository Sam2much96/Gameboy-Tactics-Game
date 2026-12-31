#ifndef UI_NARRATION_H
#define UI_NARRATION_H

/* ── The narration box: plays a knot of the story ────────────────────────────
   The GB version of Godot's UI/NarrationUI.tscn (scripts/ui/narration_ui.gd).
   It draws NarrationUI.c in this folder (the 19x12 bordered box made in
   GBMB with UI_tiles, unchanged) on
   the Window layer at the bottom of the screen and plays a knot of
   Dialogue/Dialog.ink in it, one line at a time:
     - each line types itself out (NARRATION_CHARS_PER_SEC), with the text
       sound from sounds/Sounds.c;
     - A shows the whole line if it is still typing, and otherwise goes on
       to the next line;
     - a tag line (# ask_name) stops it: narration_tick() returns
       NARRATION_TAG until the caller has done what the tag asks (the intro
       asks for the player's name, UI/writerUI/name_entry.c) and calls
       narration_resume().  A caller with nothing to do just resumes.

   It owns the Window while it plays.  Use (battle/battle.c, narrate()):

       narration_start(DIALOG_KNOT_WATER_MAP);
       while ((r = narration_tick(pressed_buttons)) != NARRATION_DONE) {
           if (r == NARRATION_TAG) narration_resume();
           ...one frame...
       }

   The code and the box are in ROM bank 3, with the story; the functions are
   BANKED. */

#include <gb/gb.h>

/* Draw the box, show the Window and start typing the knot's first line. */
void narration_start(uint8_t knot) BANKED;

#define NARRATION_DONE    0u   /* the knot has ended: Window hidden, blank */
#define NARRATION_PLAYING 1u
#define NARRATION_TAG     2u   /* stopped on a tag: see narration_tag() */

/* Once a frame, with the buttons pressed this frame. */
uint8_t narration_tick(uint8_t pressed) BANKED;

/* The tag (DIALOG_TAG_*) it stopped on, and carry on past it. */
uint8_t narration_tag(void) BANKED;
void    narration_resume(void) BANKED;

#endif /* UI_NARRATION_H */
