#ifndef UI_SETTINGS_SCREEN_H
#define UI_SETTINGS_SCREEN_H

#include <gb/gb.h>

/* ── The settings screen ─────────────────────────────────────────────────────
   Godot's scenes/settings.tscn (scripts/title/settings_screen.gd), reached
   from SETTINGS on the title screen.  It draws UI/SettingsUI.c (made in GBMB
   with UI_tiles) and lists:

     MUSIC       ON / OFF       A toggles it
     SFX         ON / OFF       A toggles it (the GB's own addition)
     GAME SPEED  0.5X - 2.0X    LEFT / RIGHT on the slider, steps of 0.1
     BACK                       A (or B) returns to the title

   UP / DOWN pick a row; the hand pointer shows which.  Every change takes
   effect and is saved at once (game_settings.h), as in Godot.

   In ROM bank 2 with the title screen; BANKED.  Called with the screen
   faded out; returns with it faded out again. */
void run_settings(void) BANKED;

#endif /* UI_SETTINGS_SCREEN_H */
