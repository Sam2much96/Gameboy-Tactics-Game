#ifndef MAPS_TILE_ATLAS_H
#define MAPS_TILE_ATLAS_H

#include <gb/gb.h>
#include "maps.h"   /* TILE_SOLID, MapAtlas */

/* ── Tile atlas: collision data for each 16x16 tileset tile ──────────────────
   The battle map is drawn from Tileset[] (src/characters/tileset.c), exported from
   tiles/gameboy_tiles.gbr with GBTD as 16x16 tiles.  One 16x16 tile fills
   exactly one grid cell, and each has one entry in TILE_FLAGS[]
   (tile_atlas.c) that says how units treat it.  Pathfinding (grid.c's
   path_walkable), enemy AI and unit spawning all skip solid cells.

   GBTD stores each 16x16 tile as four 8x8 tiles in the order top-left,
   bottom-left, top-right, bottom-right; grid.c draws them in that order.

   Adding tiles in GBTD: export "from 0 to N" again, set TILESET_TILE_COUNT
   to N + 1 and give each new tile an entry in TILE_FLAGS[].  Every 16x16
   tile takes 4 of the 128 map VRAM tile slots (see the layout in
   UI/ui_text.h), so a tileset holds at most MAP_TILES_MAX (32) tiles.

   DEFAULT_ATLAS (maps.h) bundles this tileset and table for the maps
   directly in src/Maps; a map folder brings its own (Maps/README.md). */

#define TILESET_TILE_COUNT 17u                       /* 16x16 tiles 0..16 */

extern const uint8_t TILE_FLAGS[TILESET_TILE_COUNT];


#endif /* MAPS_TILE_ATLAS_H */
