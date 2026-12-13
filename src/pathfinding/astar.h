#ifndef ASTAR_H
#define ASTAR_H

#include <gb/gb.h>

/* The grid's size is set at run time (astar_set_size, from grid_init) up
   to ASTAR_MAX_CELLS cells, which must be at least Maps/maps.h's
   MAP_MAX_CELLS. */
#define ASTAR_MAX_CELLS 320u

/* Maximum path length returned.
   The longest open-grid route on a 17x16 map is 31 steps (corner to
   corner); 64 leaves room for detours around units and terrain. */
#define ASTAR_MAX_PATH  64

/* One step in the returned path. */
typedef struct {
    uint8_t x;
    uint8_t y;
} AStarPos;

/*
 * Walkability callback.  Return non-zero if tile (x,y) can be traversed.
 *
 * Implementation: grid.c's path_walkable() (terrain + unit blockers).
 */
typedef uint8_t (*astar_walkable_fn)(uint8_t x, uint8_t y);

/* Size of the grid searched by astar_find (w*h <= ASTAR_MAX_CELLS). */
void astar_set_size(uint8_t w, uint8_t h);

/*
 * astar_find — run A* from (sx,sy) to (gx,gy).
 *
 * out_path  : caller-supplied array of at least ASTAR_MAX_PATH AStarPos.
 *             Index 0 = start tile, index (return value - 1) = goal tile.
 * walkable  : callback that says which tiles can be entered.
 *
 * Returns the number of steps written into out_path (>= 2 on success),
 * or 0 if no path exists or it is longer than ASTAR_MAX_PATH.
 */
uint8_t astar_find(uint8_t sx, uint8_t sy,
                   uint8_t gx, uint8_t gy,
                   astar_walkable_fn walkable,
                   AStarPos *out_path);

#endif /* ASTAR_H */
