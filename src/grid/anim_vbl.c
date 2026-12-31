/* Animated map tiles are copied here, in the VBlank interrupt (grid.c,
   tick_anims() picks the frame).  The interrupt runs as VBlank starts, so
   the 64-byte copy is done long before the screen is drawn again: copying
   from the main loop started too late in VBlank and ran on into the next
   frame, so a tile was drawn half old, half new (or lost bytes).
   No bank pragma: interrupt code must be in bank 0, and so must the art it
   copies (the map tilesets and characters/Waterfall_Tileset.c are). */

#include <gb/gb.h>
#include "anim_vbl.h"

volatile uint8_t       *anim_vbl_dst;   /* 0 = nothing to copy */
const uint8_t          *anim_vbl_src;

static void anim_vbl(void)
{
    uint8_t       *dst = (uint8_t *)anim_vbl_dst;
    const uint8_t *src = anim_vbl_src;
    uint8_t        n;
    if (!dst) return;
    for (n = 64u; n; n--) *dst++ = *src++;
    anim_vbl_dst = 0;
}

void anim_vbl_install(void)
{
    static uint8_t installed;
    if (installed) return;
    installed = 1u;
    CRITICAL { add_VBL(anim_vbl); }
}
