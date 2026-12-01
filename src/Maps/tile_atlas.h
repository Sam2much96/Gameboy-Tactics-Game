#ifndef MAPS_TILE_ATLAS_H
#define MAPS_TILE_ATLAS_H

#include <gb/gb.h>

/* ── Tile atlas: collision data for each 16x16 tileset tile ──────────────────
   The battle map is drawn from Tileset[] (src/tileset.c), exported from
   tiles/gameboy_tiles.gbr with GBTD as 16x16 tiles.  One 16x16 tile fills
   exactly one grid cell, and each has one entry in TILE_FLAGS[]
   (tile_atlas.c) that says how units treat it.  Pathfinding (grid.c's
   path_walkable), enemy AI and unit spawning all skip solid cells.

   GBTD stores each 16x16 tile as four 8x8 tiles in the order top-left,
   bottom-left, top-right, bottom-right; grid.c draws them in that order.

   Adding tiles in GBTD: export "from 0 to N" again, set TILESET_TILE_COUNT
   to N + 1 and give each new tile an entry in TILE_FLAGS[].  Every 16x16
   tile takes 4 of the 256 VRAM tile slots (see the layout in UI/ui_text.h,
   which moves the other graphics up automatically). */

#define TILESET_TILE_COUNT 17u                       /* 16x16 tiles 0..16 */
#define TILESET_VRAM_TILES (TILESET_TILE_COUNT * 4u) /* 8x8 tiles in VRAM  */

/* Bit flags, OR them together for a tile with several properties. */
#define TILE_WALKABLE 0x00u
#define TILE_SOLID    0x01u   /* units can't stand on or path through it */

extern const uint8_t TILE_FLAGS[TILESET_TILE_COUNT];

/* Flags for one tileset tile; tiles past the end of the table count as solid
   so a bad map can't send units into garbage. */
uint8_t tile_flags(uint8_t tile);

#endif /* MAPS_TILE_ATLAS_H */
