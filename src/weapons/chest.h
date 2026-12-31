#ifndef CHEST_H
#define CHEST_H

#include <gb/gb.h>
#include "../Maps/maps.h"         /* MapCell */
#include "../characters/unit.h"   /* Unit */

/* ── The treasure chest ──────────────────────────────────────────────────────
   Godot's treasure_chest.gd (TreasureChest): one chest on each map, on the
   cell its atlas gives (MapAtlas.chest), drawn from weapons/treasure_chest.c
   (frame 0 shut, frame 1 open).  When the player walks onto or across its
   cell, chest_step() tries to open it:
     - MP not full: the chest opens, refills the player's MP and stays open
       (empty) for the rest of the battle: "MP REFILLED";
     - MP already full: it stays shut, so it's still there for later:
       "CANNOT OPEN".
   It doesn't block anyone, and enemies walking over it don't open it. */

/* The chest for a new battle, shut, on `cell` (MAP_NO_CHEST: none). */
void chest_init(MapCell cell);

/* After the player stepped onto a cell: the line to announce, or 0 when
   there's nothing to say (not the chest's cell, or it's already empty). */
const char *chest_step(Unit *player);

void chest_refresh(void);   /* draw it for the current camera */
void chest_hide(void);      /* move it off screen (the menu is open) */

#endif /* CHEST_H */
