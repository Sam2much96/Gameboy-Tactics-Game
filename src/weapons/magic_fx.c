#pragma bank 1   /* battle scene code lives in ROM bank 1 — see battle/battle.h */

/* The magic burst; see magic_fx.h. */

#include "magic_fx.h"
#include "../UI/ui_text.h"   /* MAGIC_TILE_BASE, MAGIC_OAM */
#include "../grid/grid.h"    /* grid_oam_pos */

#define MAGIC_FRAMES 6u
#define FRAME_TIME   4u      /* VBLs per frame: Godot's FRAME_TIME 0.07 s */

static uint8_t  fx_step;     /* 0 = idle, else 1-based frame being shown */
static uint8_t  fx_timer;
static uint16_t fx_wx, fx_wy;

void magic_fx_hide(void)
{
    move_sprite(MAGIC_OAM, 0u, 0u);
}

void magic_fx_init(void)
{
    set_sprite_prop(MAGIC_OAM, 0u);
    fx_step = 0u;
    magic_fx_hide();
}

/* The 8x8 frame in the middle of the 16x16 cell. */
static void place(void)
{
    uint8_t x, y;
    if (!grid_oam_pos(fx_wx, fx_wy, &x, &y)) { magic_fx_hide(); return; }
    move_sprite(MAGIC_OAM, x + 4u, y + 4u);
}

void magic_fx_play(uint16_t wx, uint16_t wy)
{
    if (fx_step) return;     /* Godot's _playing guard */
    fx_wx = wx;
    fx_wy = wy;
    fx_step  = 1u;
    fx_timer = 0u;
    set_sprite_tile(MAGIC_OAM, MAGIC_TILE_BASE);
    place();
}

void magic_fx_refresh(void)
{
    if (fx_step) place();
}

void magic_fx_tick(void)
{
    if (!fx_step) return;
    if (++fx_timer < FRAME_TIME) return;
    fx_timer = 0u;
    if (fx_step >= MAGIC_FRAMES) {
        fx_step = 0u;
        magic_fx_hide();
        return;
    }
    set_sprite_tile(MAGIC_OAM, MAGIC_TILE_BASE + fx_step);
    fx_step++;
}

uint8_t magic_fx_playing(void)
{
    return fx_step != 0u;
}
