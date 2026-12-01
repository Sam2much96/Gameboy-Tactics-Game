#ifndef MAPS_MAPS_H
#define MAPS_MAPS_H

#include <gb/gb.h>

/* ── Battle maps ─────────────────────────────────────────────────────────────
   Each map is 10x9 tile indices into the 16x16 Tileset[], one per grid
   cell, exported from GBMB as C into this folder.  The tile atlas
   (tile_atlas.h) decides which cells are solid.

   Maps register themselves: the Makefile finds every map .c file in
   src/Maps (everything except maps.c and tile_atlas.c) and writes
   src/Maps/map_list.h, so adding a map needs no code changes.
   See src/Maps/README.md for the export settings. */

#define MAP_W 10u
#define MAP_H 9u

#define MAP_NONE 0xFFu   /* "no previous map" for maps_pick_random() */

extern const uint8_t *const MAPS[];
extern const uint8_t MAP_COUNT;

/* A random index into MAPS[].  With more than one map, it never returns
   `previous`, so the same map doesn't come up twice in a row; pass
   MAP_NONE when there is no previous map.  Seeds the random generator on
   first use from the frame counter and the DIV timer, which depend on
   exactly when the player pressed START. */
uint8_t maps_pick_random(uint8_t previous);

#endif /* MAPS_MAPS_H */
