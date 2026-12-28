#ifndef WATERFALL_SFX_H
#define WATERFALL_SFX_H

#include "../../sounds/sfx.h"

/* ── The waterfall's sound: rushing water on the noise channel ───────────────
   Plays the whole time the waterfall map is on screen (its atlas's ambient,
   atlas.c).  The registers are explained in sounds/sfx.h.

   Change the WATERFALL_SFX_* values below and rebuild, or, while the game
   runs, look up _waterfall_sfx in my_game.noi and change the bytes in
   mGBA's Tools > Memory viewer, in this order: NR41, NR42, NR43, NR44,
   frames, tail_frame, tail_nr43, period.  The sound uses the new values
   the next time it restarts (every `period` frames). */

#define WATERFALL_SFX_NR41        0x00u  /* length (unused: NR44 bit 6 is 0)   */
#define WATERFALL_SFX_NR42        0x40u  /* volume 4 of 15, held: a soft roar */
#define WATERFALL_SFX_NR43        0x24u  /* s=2, 15-bit hiss, r=4: ~16 kHz     */
#define WATERFALL_SFX_NR44        0x80u  /* start; play until restarted        */
#define WATERFALL_SFX_FRAMES      20u    /* keep channel 4 the whole period    */
#define WATERFALL_SFX_TAIL_FRAME  10u    /* halfway through, change NR43 to... */
#define WATERFALL_SFX_TAIL_NR43   0x26u  /* s=2, r=6: ~11 kHz, a lower rush    */
#define WATERFALL_SFX_PERIOD      20u    /* restart every 20 frames (1/3 s)    */

/* In WRAM, so it can be inspected and changed while the game runs. */
extern AmbientSfx waterfall_sfx;

#endif /* WATERFALL_SFX_H */
