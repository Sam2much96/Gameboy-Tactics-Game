#ifndef MAGIC_FX_H
#define MAGIC_FX_H

#include <gb/gb.h>

/* ── The magic burst ─────────────────────────────────────────────────────────
   Godot's magic_fx.gd (MagicFx): characters/Magic_1_fx.c's 6 frames, played
   once from first to last on the target of a magic attack (the player's
   MAGIC, the boss's DARK BOLT / QUAKE / DRAIN), then hidden.  Godot's frames
   are 16x16; the GB art is 8x8, so it's drawn in the middle of the target's
   cell, on one sprite (MAGIC_OAM).  The tiles are loaded with the other
   sprites (characters/sprite_art.c, MAGIC_TILE_BASE). */

void    magic_fx_init(void);
/* Start the burst on the unit drawn at world pixel (wx, wy). */
void    magic_fx_play(uint16_t wx, uint16_t wy);
void    magic_fx_tick(void);      /* once per frame */
uint8_t magic_fx_playing(void);
void    magic_fx_hide(void);
void    magic_fx_refresh(void);   /* after the camera moved */

#endif /* MAGIC_FX_H */
