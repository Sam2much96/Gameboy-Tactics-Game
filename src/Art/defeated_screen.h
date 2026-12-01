#ifndef DEFEATED_SCREEN_H
#define DEFEATED_SCREEN_H

#include <gb/gb.h>

/* Full-screen end-of-game illustration (Defeated_illustration_final.png),
   shown after both GAME WON and GAME OVER.

   Called once the battle has faded to white: fades the illustration in,
   holds it for DEFEATED_SCREEN_SECONDS with the music still playing, then
   fades back to white and returns.

   The picture uses all 256 background tiles, which overwrites the font,
   tileset and sprite tiles in VRAM. That's fine at the end of a battle,
   because the title screen and the next battle reload everything they use.

   ROM bank: this code and the image data both live in bank 3, so the call
   is BANKED and works from any bank. */

#define DEFEATED_SCREEN_SECONDS 7u

void show_defeated_screen(void) BANKED;

#endif /* DEFEATED_SCREEN_H */
