/* In bank 0 (no bank pragma): map data the battle code (bank 1) and the
   tile-animation interrupt read directly; bank 1 has no room for it. */

#include "tile_atlas.h"
#include "../characters/tileset.h"   /* Tileset[] */

MAP_ATLAS_CHECK(default, TILE_FLAGS)

/* One entry per 16x16 Tileset[] tile, in GBTD order.  Edit these to change
   which tiles block movement. */
const uint8_t TILE_FLAGS[TILESET_TILE_COUNT] = {
    TILE_WALKABLE, /*  0  grass                          */
    TILE_SOLID,    /*  1  rock / tree, dark ground       */
    TILE_WALKABLE, /*  2  grass, variant                 */
    TILE_WALKABLE, /*  3  diagonal stripes               */
    TILE_WALKABLE, /*  4  dark slope                     */
    TILE_WALKABLE, /*  5  stones, dark ground            */
    TILE_SOLID,    /*  6  weapon / object                */
    TILE_SOLID,    /*  7  skeleton-like creature         */
    TILE_SOLID,    /*  8  beetle-like creature           */
    TILE_WALKABLE, /*  9  grass, variant                 */
    TILE_SOLID,    /* 10  solid dark                     */
    TILE_SOLID,    /* 11  stones, light ground           */
    TILE_SOLID,    /* 12  rock / tree, light ground      */
    TILE_SOLID,    /* 13  skeleton-like creature, light  */
    TILE_SOLID,    /* 14  beetle-like creature, dark     */
    TILE_WALKABLE, /* 15  blank                          */
    TILE_SOLID,    /* 16  hand pointer (not terrain)     */
};

/* The shared battle tileset, used by every map directly in src/Maps.
   Godot's PLAYER_START is (2,2); the GB keeps the player in the top-left
   corner and both enemies on (7,7), un-stacked by battle.c.  The treasure
   chest is on (2,1), its place in Godot's scenes/main.tscn (Godot's desert
   and grass maps don't move it); that cell is open on Map_1 and Grass. */
const MapAtlas DEFAULT_ATLAS = {
    Tileset, TILESET_TILE_COUNT, TILE_FLAGS,
    0, 0u,                 /* no animated tiles */
    { 0u, 0u },            /* player start */
    { 7u, 7u },            /* enemy start  */
    0,                     /* collision from the tiles above */
    0,                     /* no background sound */
    0, 0u,                 /* the usual enemy and boss_1 */
    { 2u, 1u },            /* treasure chest */
};
