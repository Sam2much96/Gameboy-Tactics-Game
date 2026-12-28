/* The waterfall map's background sound; see waterfall_sfx.h.  No bank
   pragma: it is data in WRAM, set up at start-up from bank 0. */

#include "waterfall_sfx.h"

AmbientSfx waterfall_sfx = {
    {
        WATERFALL_SFX_NR41, WATERFALL_SFX_NR42,
        WATERFALL_SFX_NR43, WATERFALL_SFX_NR44,
        WATERFALL_SFX_FRAMES, WATERFALL_SFX_TAIL_FRAME,
        WATERFALL_SFX_TAIL_NR43,
    },
    WATERFALL_SFX_PERIOD,
};
