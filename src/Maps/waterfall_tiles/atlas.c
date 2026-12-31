/* In bank 0 (no bank pragma): map data the battle code (bank 1) and the
   tile-animation interrupt read directly; bank 1 has no room for it. */

/* The waterfall map (Waterfall.c, 17x16 cells, scrolls) and its tileset
   (Waterfall_tiles.c, exported from tiles/Waterfall_tiles.gbr).  See
   src/Maps/README.md for how a map folder works. */

#include "../maps.h"
#include "Waterfall_tiles.h"
#include "Waterfall.h"
#include "waterfall_sfx.h"
#include "../../characters/Waterfall_Tileset.h"   /* WaterfallTiles[] */

/* One entry per 16x16 Waterfall_tiles tile, in GBTD order.  The map's
   collision comes from Waterfall_collision below; this table sets the
   tileset's size and is what a cell would use without that grid. */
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

/* Which cells block movement, one per map cell, row by row (17 x 16), as in
   the collision drawing: X = solid, _ = walkable.  Per cell rather than
   per tile because some tiles are walkable in one place and solid in another
   (slope tile 12 is walkable at (11,12) but solid at (6,13) and (9,13)). */
#define X TILE_SOLID
#define _ TILE_WALKABLE
static const uint8_t Waterfall_collision[] = {
/*  0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 */
    X, X, X, X, X, X, X, X, X, X, X, X, X, X, X, X, X,   /*  0  cliff top */
    X, X, X, X, _, X, X, X, X, X, X, _, X, X, X, X, X,   /*  1  cliff, canopy; ground on both sides */
    X, X, X, X, _, X, X, X, X, X, X, _, X, X, X, X, X,   /*  2 */
    X, X, X, X, _, X, X, X, X, X, X, _, X, X, X, X, X,   /*  3 */
    X, X, X, X, _, X, X, X, X, X, X, _, X, X, X, X, X,   /*  4  waterfall and trunks */
    X, X, X, X, _, X, X, X, X, X, _, _, X, X, X, X, X,   /*  5  tree roots; root tips on the right */
    X, X, X, X, _, X, X, X, X, X, X, _, X, X, X, X, X,   /*  6  tree base (9,0,0,3 and roots) blocks */
    X, X, X, X, _, _, _, _, _, _, _, _, X, X, X, X, X,   /*  7  open ground */
    X, X, X, X, _, _, _, _, _, _, _, _, X, X, X, X, X,   /*  8 */
    X, X, X, X, _, _, _, _, _, _, _, _, X, X, X, X, X,   /*  9 */
    X, X, X, X, _, _, _, _, _, _, _, _, X, X, X, X, X,   /* 10 */
    X, X, X, X, _, _, _, _, _, _, _, _, X, X, X, X, X,   /* 11 */
    X, X, X, X, X, _, _, _, _, _, _, _, X, X, X, X, X,   /* 12  slope top on the left blocks */
    X, X, X, X, X, X, X, _, X, X, X, X, X, X, X, X, X,   /* 13  only the top of the stairs is open */
    X, X, X, X, X, X, X, _, X, X, X, X, X, X, X, X, X,   /* 14  the stairs */
    X, X, X, X, X, X, X, _, X, X, X, X, X, X, X, X, X,   /* 15  the stairs */
};
#undef X
#undef _
MAP_COLLISION_CHECK(waterfall_tiles, Waterfall_collision,
                    Waterfall_mapWidth, Waterfall_mapHeight)

/* The map paints tile 1 (waterfall) and tile 30 (river).  The waterfall
   flows through the 8 frames of its own tileset, WaterfallTiles in
   characters/Waterfall_Tileset.c (from tiles/waterfalls_tiles.gbr), one every
   6 frames; the river flips between tiles 30 and 31. */
#define WATERFALL_FRAMES 8u
static const TileAnim Waterfall_anims[] = {
    {  1u,  0u,  0u,  6u, WaterfallTiles, WATERFALL_FRAMES },  /* waterfall */
    { 30u, 30u, 31u, 24u, 0, 0u },                             /* river     */
};

const MapAtlas waterfall_tiles_atlas = {
    Waterfall_tiles,
    (uint8_t)sizeof(Waterfall_flags),
    Waterfall_flags,
    Waterfall_anims,
    (uint8_t)(sizeof(Waterfall_anims) / sizeof(Waterfall_anims[0])),
    { 7u,  7u },   /* player: just below the tree's base               */
    { 7u, 15u },   /* enemies: on the stairs (the second one starts on
                      the step above, (7,14))                          */
    Waterfall_collision,
    &waterfall_sfx,   /* rushing water, the whole round (waterfall_sfx.h) */
    0, 0u,            /* the usual enemy and boss_1 */
    { 10u, 5u },      /* treasure chest: in the tree's roots ("something
                         glints at its roots"); Godot's spot is the tree */
};
