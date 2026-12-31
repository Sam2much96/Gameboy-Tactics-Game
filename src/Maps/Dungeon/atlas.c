/* In bank 0 (no bank pragma): map data the battle code (bank 1) and the
   tile-animation interrupt read directly; bank 1 has no room for it. */

/* The dungeon (Dungeon_Map.c, 10x10, a walled room) and its tileset
   (Dungeon_Tiles.c, from tiles/Dungeon_tileset.gbr): the 4th and last map,
   where the boss (Boss_2, battle/boss.c) waits.  See src/Maps/README.md for
   how a map folder works. */

#include "../maps.h"
#include "Dungeon_Tiles.h"

/* One entry per 16x16 Dungeon_Tiles tile, in GBTD order.  The walls around
   the room block; only the cobbled floor can be walked on. */
static const uint8_t Dungeon_flags[] = {
    TILE_SOLID,    /*  0  wall, top-left corner     */
    TILE_SOLID,    /*  1  wall, top                 */
    TILE_SOLID,    /*  2  wall, top                 */
    TILE_SOLID,    /*  3  wall, top-right corner    */
    TILE_SOLID,    /*  4  wall, right               */
    TILE_SOLID,    /*  5  wall, right, lower end    */
    TILE_SOLID,    /*  6  wall, bottom-right corner */
    TILE_SOLID,    /*  7  wall, bottom              */
    TILE_SOLID,    /*  8  wall, bottom              */
    TILE_SOLID,    /*  9  wall, bottom-left corner  */
    TILE_SOLID,    /* 10  wall, left                */
    TILE_SOLID,    /* 11  wall, left, lower end     */
    TILE_WALKABLE, /* 12  cobbled floor             */
    TILE_SOLID,    /* 13  dark stone                */
};
MAP_ATLAS_CHECK(Dungeon, Dungeon_flags)

/* Only the boss fights here, as in Godot's Dungeon_Map. */
static const MapEnemy Dungeon_enemies[] = {
    { MAP_UNIT_BOSS_2, { 7u, 7u } },   /* the far corner of the room */
};

const MapAtlas Dungeon_atlas = {
    DungeonTiles,
    (uint8_t)sizeof(Dungeon_flags),
    Dungeon_flags,
    0, 0u,                     /* no animated tiles */
    { 2u, 2u },                /* player: Godot's start cell (2,2) */
    { 7u, 7u },                /* enemy_start (unused: see the list below) */
    0,                         /* collision from the tiles above */
    0,                         /* no background sound */
    Dungeon_enemies,
    (uint8_t)(sizeof(Dungeon_enemies) / sizeof(Dungeon_enemies[0])),
    { 8u, 1u },                /* treasure chest: the room's top-right corner
                                  (Godot's spot is a wall on this map) */
};
