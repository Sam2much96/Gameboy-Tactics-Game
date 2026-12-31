#ifndef CHARACTERS_SPRITE_ART_H
#define CHARACTERS_SPRITE_ART_H

#include <gb/gb.h>

/* Loads every battle sprite's art into sprite VRAM, at the places
   UI/ui_text.h lays out: the player, the enemies, the sword swing, the
   magic burst and the treasure chest.  The enemies' art is either Enemy and
   Boss_1 (boss2 = 0) or the dungeon boss, Boss_2 (boss2 = 1): they share
   one place in VRAM, as no battle has both.  The art (the GBTD exports in characters/ and
   weapons/) lives with this code in ROM bank 3, out of the battle code's
   bank 1, which has no room left for it. */
void sprite_art_load(uint8_t boss2) BANKED;

#endif /* CHARACTERS_SPRITE_ART_H */
