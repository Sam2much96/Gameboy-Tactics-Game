#ifndef MAPS_MAPS_H
#define MAPS_MAPS_H

#include <gb/gb.h>

/* ── Battle maps ─────────────────────────────────────────────────────────────
   A map is a grid of 16x16 tile indices exported from GBMB (1 plane, 8 bits),
   one per grid cell, drawn from a 16x16 GBTD tileset whose collision table
   (MapAtlas.flags) says which cells are solid.  A map bigger than the
   10x9-cell screen scrolls (grid/grid.c's camera).

   Maps register themselves: the Makefile writes src/Maps/map_list.h from
     - every map .c file directly in src/Maps, drawn with the shared battle
       tileset (src/tileset.c) and its table in tile_atlas.c;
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

#define MAP_NONE 0xFFu   /* "no previous map" for maps_pick_random() */

/* Collision flags, one per 16x16 tile; OR them together. */
#define TILE_WALKABLE 0x00u
#define TILE_SOLID    0x01u   /* units can't stand on or path through it */

typedef struct { uint8_t x, y; } MapCell;

/* An animated tile: cells painted with `tile` alternate between the art of
   frame_a and frame_b, swapping every `period` frames (60 = one second). */
typedef struct {
    uint8_t tile;
    uint8_t frame_a;
    uint8_t frame_b;
    uint8_t period;
} TileAnim;

typedef struct {
    const uint8_t  *tiles;        /* GBTD 16x16 tile data, 64 bytes each   */
    uint8_t         tile_count;   /* 16x16 tiles (<= MAP_TILES_MAX)        */
    const uint8_t  *flags;        /* tile_count collision entries          */
    const TileAnim *anims;
    uint8_t         anim_count;
    MapCell         player_start; /* nearest open cell is used if solid    */
    MapCell         enemy_start;  /* every enemy starts here, un-stacked   */
} MapAtlas;

typedef struct {
    const uint8_t  *data;         /* w*h tile indices, row by row          */
    uint8_t         w, h;
    const MapAtlas *atlas;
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

/* A random index into MAPS[].  With more than one map, it never returns
   `previous`, so the same map doesn't come up twice in a row; pass
   MAP_NONE when there is no previous map.  Seeds the random generator on
   first use from the frame counter and the DIV timer, which depend on
   exactly when the player pressed START. */
uint8_t maps_pick_random(uint8_t previous);

#endif /* MAPS_MAPS_H */
