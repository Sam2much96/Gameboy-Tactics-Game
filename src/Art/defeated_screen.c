#pragma bank 3   /* same bank as the image data in Defeated_illustration_final.c */

#include <gb/gb.h>
#include "defeated_screen.h"
#include "Defeated_illustration_final.h"
#include "../fade.h"
#include "../sounds/Sounds.h"

/* The DMG runs at ~59.7 frames per second. */
#define FRAMES_PER_SECOND 60u

void show_defeated_screen(void) BANKED
{
    uint16_t frames;
    uint8_t  old_lcdc;

    /* The battle has already faded to white (BGP = 0xFF), so loading VRAM
       with the display off doesn't flash anything. */
    DISPLAY_OFF;
    music_next();   /* a new scene: the next song in the playlist */
    HIDE_SPRITES;
    HIDE_WIN;
    move_bkg(0u, 0u);

    /* All 256 tiles at 0x8000, which tile indices 0-255 address directly in
       LCDC's 0x8000 mode.  nb_tiles is a uint8_t, so load it in two halves. */
    old_lcdc = LCDC_REG;
    LCDC_REG |= LCDCF_BG8000;
    set_bkg_data(0u,   128u, Defeated_illustration_final_tiles);
    set_bkg_data(128u, 128u, Defeated_illustration_final_tiles + 128u * 16u);
    set_bkg_tiles(0u, 0u,
                  Defeated_illustration_final_WIDTH  / 8u,
                  Defeated_illustration_final_HEIGHT / 8u,
                  Defeated_illustration_final_map);

    SHOW_BKG;
    DISPLAY_ON;
    fadein();

    for (frames = DEFEATED_SCREEN_SECONDS * FRAMES_PER_SECOND; frames; frames--) {
        wait_vbl_done();
        music_update();   /* keeps the song going; restores bank 3 afterwards */
    }

    fadeout();
    DISPLAY_OFF;
    LCDC_REG = old_lcdc & ~LCDCF_ON;   /* main() turns the display back on */
}
