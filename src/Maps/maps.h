#ifndef MAPS_MAPS_H
#define MAPS_MAPS_H

#include <gb/gb.h>
#include "../sounds/sfx.h"   /* AmbientSfx */

/* ── Battle maps ─────────────────────────────────────────────────────────────
   A map is a grid of 16x16 tile indices exported from GBMB (1 plane, 8 bits),
   one per grid cell, drawn from a 16x16 GBTD tileset whose collision table
   (MapAtlas.flags) says which cells are solid.  A map bigger than the
   10x9-cell screen scrolls (grid/grid.c's camera).

   Maps register themselves, in the order Maps/order.txt gives (the order
   they're played in): the Makefile writes src/Maps/map_list.h from
     - every map .c file directly in src/Maps, drawn with the shared battle
       tileset (src/characters/tileset.c) and its table in tile_atlas.c;
     - every folder src/Maps/<name>/ that has an atlas.c: the folder holds one
       GBMB map, its own GBTD tileset, and atlas.c, which defines
       `const MapAtlas <name>_atlas` (tileset, collision, animated tiles,
       spawn cells).
   See src/Maps/README.md for the export settings. */

/* The screen shows 10x9 cells; a map is at least that and at most 32 cells
   on a side (the BKG tilemap holds 16x16 cells and the camera streams the
   rest in) and MAP_MAX_CELLS cells in all (grid and A* memory). */
#define MAP_MIN_W      10u
#define MAP_MIN_H       9u
#define MAP_MAX_SIDE   32u
#define MAP_MAX_CELLS 320u

/* A tileset fills BKG VRAM tiles 128-255: at most 32 16x16 tiles. */
#define MAP_TILES_MAX  32u

#define MAP_NONE 0xFFu   /* "no map yet" for maps_next() */

/* Collision flags, one per 16x16 tile; OR them together. */
#define TILE_WALKABLE 0x00u
#define TILE_SOLID    0x01u   /* units can't stand on or path through it */

typedef struct { uint8_t x, y; } MapCell;

/* An enemy a map puts on the field (MapAtlas.enemies): which kind, and the
   cell it starts on (the nearest open cell if that one is taken). */
#define MAP_UNIT_ENEMY   0u   /* Enemy1, ENEMY_STATS                         */
#define MAP_UNIT_BOSS_1  1u   /* boss_1's art, ENEMY_STATS                   */
#define MAP_UNIT_BOSS_2  2u   /* Boss_2: the dungeon's boss (battle/boss.c)  */
typedef struct {
    uint8_t kind;
    MapCell start;
} MapEnemy;

/* An animated tile: cells painted with `tile` change their art every
   `period` frames (60 = one second), either
     - between two tiles of the map's own tileset, frame_a and frame_b; or
     - through the `frame_count` 16x16 tiles of a separate GBTD tileset,
       `frames` (exported like a map tileset: "All tiles as one unit"), in
       order, then from the first again.  frame_a and frame_b are unused. */
typedef struct {
    uint8_t        tile;
    uint8_t        frame_a;
    uint8_t        frame_b;
    uint8_t        period;
    const uint8_t *frames;       /* 0 = use frame_a / frame_b              */
    uint8_t        frame_count;
} TileAnim;

typedef struct {
    const uint8_t  *tiles;        /* GBTD 16x16 tile data, 64 bytes each   */
    uint8_t         tile_count;   /* 16x16 tiles (<= MAP_TILES_MAX)        */
    const uint8_t  *flags;        /* tile_count collision entries          */
    const TileAnim *anims;
    uint8_t         anim_count;
    MapCell         player_start; /* nearest open cell is used if solid    */
    MapCell         enemy_start;  /* every enemy starts here, un-stacked   */
    const uint8_t  *collision;    /* optional: one flag per map cell, row
                                     by row (w*h), used instead of `flags`
                                     when the same tile is solid in one
                                     place and walkable in another; 0 = go
                                     by each cell's tile                    */
    const AmbientSfx *ambient;    /* optional: a background sound on the
                                     noise channel while the map is on
                                     screen (sounds/sfx.h); 0 = none        */
    const MapEnemy *enemies;      /* optional: who fights on this map, and
                                     where; 0 = the usual enemy and boss_1,
                                     both from enemy_start                 */
    uint8_t         enemy_count;  /* at most 2 (ENEMY_COUNT in battle.c)   */
    MapCell         chest;        /* the treasure chest's cell (a walkable
                                     one), or MAP_NO_CHEST                 */
} MapAtlas;

#define MAP_NO_CHEST { 0xFFu, 0xFFu }

typedef struct {
    const uint8_t  *data;         /* w*h tile indices, row by row          */
    uint8_t         w, h;
    const MapAtlas *atlas;
    const char     *name;         /* its GBMB label, e.g. "Map_1"          */
} MapDef;

extern const MapDef  MAPS[];
extern const uint8_t MAP_COUNT;

/* The shared battle tileset's atlas (tile_atlas.c), used by every map
   directly in src/Maps. */
extern const MapAtlas DEFAULT_ATLAS;

/* Checks a folder map's tileset at compile time: put
   MAP_ATLAS_CHECK(waterfall_tiles, Waterfall_flags) in its atlas.c. */
#define MAP_ATLAS_CHECK(name, flags) \
    typedef char name##_tileset_must_have_at_most_32_tiles \
        [(sizeof(flags) <= MAP_TILES_MAX) ? 1 : -1];

/* Checks a per-cell collision grid against its map's size:
   MAP_COLLISION_CHECK(waterfall_tiles, Waterfall_collision,
                       Waterfall_mapWidth, Waterfall_mapHeight) */
#define MAP_COLLISION_CHECK(name, grid, w, h) \
    typedef char name##_collision_must_have_one_entry_per_cell \
        [(sizeof(grid) == (w) * (h)) ? 1 : -1];

/* The map after `current` in MAPS[], which is in Maps/order.txt's order:
   MAP_NONE gives the first map (and so does the last, though run_battle()
   returns to the title after the last map instead). */
uint8_t maps_next(uint8_t current);

/* The story knot (Dialogue/Dialog.ink, DIALOG_KNOT_*) told when map `map`
   begins, or DIALOG_NO_KNOT; the list is MAP_STORY[] in maps.c. */
uint8_t maps_story_knot(uint8_t map);

#endif /* MAPS_MAPS_H */
