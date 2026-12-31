#ifndef GRID_ANIM_VBL_H
#define GRID_ANIM_VBL_H

#include <gb/gb.h>

/* The animated-tile copy done in the VBlank interrupt (anim_vbl.c): set
   anim_vbl_src (64 bytes of 16x16 tile art in bank 0) and then
   anim_vbl_dst (its place in VRAM); the next VBlank copies it and clears
   anim_vbl_dst. */
extern volatile uint8_t *anim_vbl_dst;
extern const uint8_t    *anim_vbl_src;

/* Add the handler to the VBlank interrupt (once; later calls do nothing). */
void anim_vbl_install(void);

#endif /* GRID_ANIM_VBL_H */
