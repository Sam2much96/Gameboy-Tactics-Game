#ifndef UI_NAME_ENTRY_H
#define UI_NAME_ENTRY_H

#include <gb/gb.h>

/* ── The story's intro and the name entry ────────────────────────────────────
   Godot's scenes/name_entry.tscn (scripts/title/name_entry.gd) and its
   writer keyboard (UI/WriterUI.tscn, scripts/ui/writer_ui.gd).  Between the
   title screen and the first battle, it plays the story's `intro` knot in the
   narration box; when the intro reaches its `# ask_name` tag, the box is put
   away and the writer, drawn on UI/writerUI/WriterUI.c (made in GBMB), asks
   for the player's name:

       A        type the letter under the hand, or finish on END
       B        delete the last letter
       START    finish
       D-pad    move the hand (left / right wrap round a row, up / down
                wrap between the top and bottom rows)

   Up to NAME_MAX letters.  The name becomes the story's {player_name}
   (Dialogue/dialog.h), so every narration after it uses it; finishing with
   nothing typed keeps the story's own "Hero", as Godot does.  Then the intro
   goes on to its end.

   In ROM bank 4; BANKED.  Called with the screen faded out; returns with it
   faded out and the display off. */

#define NAME_MAX 8u

/* The name typed, "" until one has been. */
extern char player_name[NAME_MAX + 1u];

void run_intro(void) BANKED;

#endif /* UI_NAME_ENTRY_H */
