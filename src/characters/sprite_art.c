#pragma bank 3   /* the art, kept out of bank 1; see sprite_art.h */

#include <gb/gb.h>
#include "sprite_art.h"
#include "../UI/ui_text.h"           /* *_TILE_BASE */

#include "player.c"                  /* Player[]  */
#include "Enemy1.h"
#include "Enemy1.c"                  /* Enemy[]   */
#include "boss_1.h"
#include "boss_1.c"                  /* Boss_1[]  */
#include "Boss_2.h"
#include "Boss_2.c"                  /* Boss_2[]: 2 sets x 4 facings */
#include "Magic_1_fx.h"
#include "Magic_1_fx.c"              /* MagicFX[]: 6 8x8 frames */
#include "../weapons/weapons.h"
#include "../weapons/weapons.c"      /* Sword[]   */
#include "../weapons/treasure_chest.h"
#include "../weapons/treasure_chest.c" /* TreasureChest[]: shut, open */

void sprite_art_load(uint8_t boss2) BANKED
{
    set_sprite_data(PLAYER_TILE_BASE, 16u, Player);
    if (boss2) {
        set_sprite_data(BOSS2_TILE_BASE, 32u, Boss_2);
    } else {
        set_sprite_data(ENEMY_TILE_BASE, 16u, Enemy);
        set_sprite_data(BOSS_TILE_BASE,  16u, Boss_1);
    }
    set_sprite_data(MAGIC_TILE_BASE,   6u, MagicFX);
    set_sprite_data(WEAPON_TILE_BASE, 32u, Sword);
    set_sprite_data(CHEST_TILE_BASE,   8u, TreasureChest);
}
