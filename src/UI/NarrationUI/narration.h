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
     - tag lines (# ask_name) are skipped: nothing here asks for a name yet.

   It owns the Window while it plays.  Use (battle/battle.c, narrate()):

       narration_start(DIALOG_KNOT_WATER_MAP);
       while (narration_tick(pressed_buttons)) { ...one frame... }

   The code and the box are in ROM bank 3, with the story; the functions are
   BANKED. */

#include <gb/gb.h>

/* Draw the box, show the Window and start typing the knot's first line. */
void narration_start(uint8_t knot) BANKED;

/* Once a frame, with the buttons pressed this frame.  Returns 1 while the
   knot plays, 0 once it has ended (the Window is then hidden and blank). */
uint8_t narration_tick(uint8_t pressed) BANKED;

#endif /* UI_NARRATION_H */
