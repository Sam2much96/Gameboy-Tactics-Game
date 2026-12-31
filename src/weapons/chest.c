#pragma bank 1   /* battle scene code lives in ROM bank 1 — see battle/battle.h */

/* The treasure chest; see chest.h. */

#include "chest.h"
#include "../UI/ui_text.h"     /* CHEST_TILE_BASE, CHEST_OAM_BASE */
#include "../grid/grid.h"      /* CELL_PX_X/Y, grid_oam_pos */

#define CLOSED_FRAME 0u
#define OPEN_FRAME   1u

static uint8_t chest_x, chest_y;
static uint8_t chest_on;       /* this map has a chest */
static uint8_t chest_open;

static void show_frame(void)
{
    uint8_t base = CHEST_TILE_BASE + (chest_open ? OPEN_FRAME : CLOSED_FRAME) * 4u;
    /* GBTD column-major → OAM row-major (+1↔+2), as the units */
    set_sprite_tile(CHEST_OAM_BASE + 0u, base + 0u);
    set_sprite_tile(CHEST_OAM_BASE + 1u, base + 2u);
    set_sprite_tile(CHEST_OAM_BASE + 2u, base + 1u);
    set_sprite_tile(CHEST_OAM_BASE + 3u, base + 3u);
}

void chest_hide(void)
{
    uint8_t i;
    for (i = 0u; i < 4u; i++) move_sprite(CHEST_OAM_BASE + i, 0u, 0u);
}

void chest_init(MapCell cell)
{
    uint8_t i;
    chest_on   = (cell.x != 0xFFu);
    chest_x    = cell.x;
    chest_y    = cell.y;
    chest_open = 0u;
    for (i = 0u; i < 4u; i++) set_sprite_prop(CHEST_OAM_BASE + i, 0u);
    show_frame();
    chest_hide();
}

void chest_refresh(void)
{
    uint8_t x, y;
    if (!chest_on ||
        !grid_oam_pos(CELL_PX_X(chest_x), CELL_PX_Y(chest_y), &x, &y)) {
        chest_hide();
        return;
    }
    move_sprite(CHEST_OAM_BASE + 0u, x,      y);
    move_sprite(CHEST_OAM_BASE + 1u, x + 8u, y);
    move_sprite(CHEST_OAM_BASE + 2u, x,      y + 8u);
    move_sprite(CHEST_OAM_BASE + 3u, x + 8u, y + 8u);
}

const char *chest_step(Unit *player)
{
    if (!chest_on || chest_open ||
        player->gx != chest_x || player->gy != chest_y) return 0;
    if (player->mp >= player->max_mp) return "CANNOT OPEN";
    player->mp = player->max_mp;
    chest_open = 1u;
    show_frame();
    return "MP REFILLED";
}
