#ifndef CHARACTERS_SPRITE_ART_H
#define CHARACTERS_SPRITE_ART_H

#include <gb/gb.h>

/* Loads every battle sprite's art into sprite VRAM, at the places
   UI/ui_text.h lays out: the player, the enemy, both bosses, the sword
   swing and the magic burst.  The art (the GBTD exports in characters/ and
   weapons/) lives with this code in ROM bank 3, out of the battle code's
   bank 1, which has no room left for it. */
void sprite_art_load(void) BANKED;

#endif /* CHARACTERS_SPRITE_ART_H */
