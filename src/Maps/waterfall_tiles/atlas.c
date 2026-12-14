#pragma bank 1   /* battle scene code lives in ROM bank 1 — see battle/battle.h */

/* The waterfall map (Waterfall.c, 17x16 cells, scrolls) and its tileset
   (Waterfall_tiles.c, exported from tiles/Waterfall_tiles.gbr).  See
   src/Maps/README.md for how a map folder works. */

#include "../maps.h"
#include "Waterfall_tiles.h"

/* One entry per 16x16 Waterfall_tiles tile, in GBTD order.  Edit these to
   change which tiles block movement. */
static const uint8_t Waterfall_flags[] = {
    TILE_WALKABLE, /*  0  ground under the trunk, roots   */
    TILE_SOLID,    /*  1  waterfall, frame 1 (animated)   */
    TILE_SOLID,    /*  2  waterfall, frame 2              */
    TILE_WALKABLE, /*  3  ground, root on the right       */
    TILE_SOLID,    /*  4  tree roots                      */
    TILE_SOLID,    /*  5  tree roots                      */
    TILE_SOLID,    /*  6  tree roots                      */
    TILE_WALKABLE, /*  7  ground, root tip                */
    TILE_SOLID,    /*  8  tree roots                      */
    TILE_WALKABLE, /*  9  ground, root on the left        */
    TILE_WALKABLE, /* 10  stairs                          */
    TILE_WALKABLE, /* 11  grassy slope                    */
    TILE_WALKABLE, /* 12  rock edge, ground               */
    TILE_SOLID,    /* 13  cliff rocks                     */
    TILE_SOLID,    /* 14  cliff rocks                     */
    TILE_SOLID,    /* 15  cliff rocks                     */
    TILE_SOLID,    /* 16  tree trunk                      */
    TILE_SOLID,    /* 17  tree trunk                      */
    TILE_WALKABLE, /* 18  ground, root tip                */
    TILE_WALKABLE, /* 19  ground, cracks                  */
    TILE_SOLID,    /* 20  tree roots                      */
    TILE_WALKABLE, /* 21  ground, root tip                */
    TILE_SOLID,    /* 22  tree roots                      */
    TILE_WALKABLE, /* 23  ground, root tip                */
    TILE_WALKABLE, /* 24  ground, root tip                */
    TILE_SOLID,    /* 25  tree trunk                      */
    TILE_SOLID,    /* 26  tree trunk                      */
    TILE_SOLID,    /* 27  tree trunk                      */
    TILE_WALKABLE, /* 28  ground                          */
    TILE_SOLID,    /* 29  tree canopy                     */
    TILE_SOLID,    /* 30  river, frame 1 (animated)       */
    TILE_SOLID,    /* 31  river, frame 2                  */
};
MAP_ATLAS_CHECK(waterfall_tiles, Waterfall_flags)

/* The map paints tile 1 (waterfall) and tile 30 (river); each flips to its
   second frame and back. */
static const TileAnim Waterfall_anims[] = {
    {  1u,  1u,  2u, 12u },   /* waterfall: tiles 1 & 2   */
    { 30u, 30u, 31u, 24u },   /* river:     tiles 30 & 31 */
};

const MapAtlas waterfall_tiles_atlas = {
    Waterfall_tiles,
    (uint8_t)sizeof(Waterfall_flags),
    Waterfall_flags,
    Waterfall_anims,
    (uint8_t)(sizeof(Waterfall_anims) / sizeof(Waterfall_anims[0])),
    { 7u,  6u },   /* player: just under the tree's roots              */
    { 7u, 15u },   /* enemies: on the stairs (the second one starts on
                      the step above, (7,14))                          */
};
