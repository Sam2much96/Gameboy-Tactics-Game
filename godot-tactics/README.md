# Gameboy Tactics Game

A turn-based tactics game in Godot 4.7, styled after the Game Boy. You fight one battle on
each map in `Map/`, and winning the last one wins the game. `CODEBASE.md` walks through the
code, and `ASSETS.md` lists where the assets came from.

## Collision atlas: which tiles block movement

`resources/terrain_tileset.tres` is the one TileSet the battle grid (`scenes/main.tscn`) and
every map in `Map/` use. It cuts `character/16x16_gameboy_tileset_1.png` into 16×16 tiles.
Its **Physics Layer 0** says which tiles are solid: a tile with a collision polygon on that
layer can't be walked onto or pathed through. A tile without one is walkable.

### How the game uses it

- `TacticsGrid.is_walkable()` (`scripts/core/tile_map.gd`) treats a cell as walkable only if
  the map painted a tile there and that tile has no collision polygon on layer 0
  (`COLLISION_LAYER`).
- When a map loads, `TacticsGrid.load_map()` rebuilds the A* grid and marks every
  unwalkable cell solid. Player paths, enemy movement, the cell an enemy approaches to
  attack, and spawn placement all go around solid cells.
- A unit whose start cell is solid gets moved to the nearest walkable cell
  (`BattleSetup.resolve_start_positions()`).
- Only whether a polygon exists matters, not its shape. By convention every solid tile
  gets the full square.

### Tiles that block now

Coordinates are `(column, row)` in the atlas, counting from 0, as Godot's TileSet editor
shows them.

| What | Tiles |
|---|---|
| Crystals | (1,0) (4,0) |
| Bushes | (2,0) (3,0) |
| Small stones | (5,0) (7,0) |
| Cactus | (21,0) |
| Big plants | (7,1) (6,2) |
| Big tree: canopy | (20,1) |
| Big tree: trunk | (21,1) (22,1) (23,1) (0,1) (1,1) |
| Big tree: roots | (10,1) (11,1) (1,2) (2,2) (5,2) |
| Waterfall (animated, `waterfalls_tileset.png`) | source 1, tile (0,0) |
| Old waterfall (animated, no longer used by `Water_Map`) | (8,1) |
| Lake water (animated) | (17,1) |
| Cliffs and rock | (14,1) (16,1) (14,2) (15,2) (16,2) |
| Dungeon walls, pillars and abyss (source 2, `Dungeon_tiles.png`) | every tile except the floors (1,1) (1,2) (2,2); the dotted dark tile (2,1) is the abyss around the platforms |

Every other terrain tile is walkable: grass, sand, dunes, paths, stairs, the skeleton.
(9,1) and (18,1) aren't tiles of their own: they're the second animation frames of the
waterfall and the lake (see below).
Row 0, columns 10–17, holds the window frames and menu hand. The UI cuts those at 8×8,
so they aren't terrain tiles.

### Animated tiles: waterfall and lake

Three tiles in `terrain_tileset.tres` animate:

| Tile | Frames | Used on |
|---|---|---|
| Waterfall: source 1 (`character/waterfalls_tileset.png`), tile (0,0) | 8 frames, 0.125 s each | the waterfall columns on both sides of `Water_Map` |
| Old waterfall (8,1) | (8,1), then (9,1), 0.5 s each | no map uses it now |
| Lake water (17,1) | (17,1), then (18,1), 0.5 s each | the lake on both sides of `Water_Map` |

The TileSet has three images (atlas sources): source 0 is `16x16_gameboy_tileset_1.png`,
source 1 is the 8-frame waterfall strip, and source 2 is `Dungeon_tiles.png` (walls and
floors for `Dungeon_Map`). In the TileMap panel, pick the image from
the **Tiles** list on the left before painting. `load_map()` keeps each cell's source,
so tiles from either image work in any map.

Godot reads an animated tile's frames from the tiles to its right in the image. That's why
the frame tiles (9,1) and (18,1) aren't registered as tiles of their own. Paint the
waterfall and the lake with (8,1) and (17,1) and they animate on every map. If a map paints
a frame tile such as (9,1), the game draws the animated tile it belongs to. Every frame of
an animated tile shares that tile's collision, so both waterfall frames and both lake
frames are solid.

**To change an animation:** in the TileSet panel's **Select** tab, click the tile. Then,
under **Animation** in the inspector:
- **Frame Count** sets how many frames there are.
- **Frames > Duration** sets how long each frame lasts.
- **Speed** speeds the whole animation up or slows it down.

In the text file these are the `8:1/animation_frames_count` and
`8:1/animation_frame_N/duration` lines. To animate another tile, put its frames side by side
in the tileset image. Then, in the **Setup** tab, delete the frame tiles to its right if
they exist, and give the first tile a Frame Count.

### Changing which tiles block, in the Godot editor

1. In the FileSystem dock, double-click `resources/terrain_tileset.tres`. The **TileSet**
   panel opens at the bottom of the editor. (Selecting the `TileMap` node in `main.tscn` or
   a map also opens it.)
2. Select the tileset image under **Tile Sources** on the left, then switch to the
   **Paint** tab at the top of the panel.
3. Under **Paint Properties**, choose **Physics > Physics Layer 0**. The polygon editor
   should show the full square. If it's empty, click **Reset to default tile shape**, or
   draw the square from (-8,-8) to (8,8).
4. **To make a tile block:** left-click it in the atlas view. The polygon is painted onto
   it, and the tile is shaded.
5. **To make a tile walkable again:** right-click it to remove its polygon.
6. Save with Ctrl+S (Cmd+S on macOS). The change applies to all three maps and the
   battle grid at once. You don't need to change any code.

### Changing it by hand in the text file

Each tile in the `.tres` file has a line such as `5:0/0 = 0`. A solid tile also has a
polygon line right under it:

```ini
5:0/0 = 0
5:0/0/physics_layer_0/polygon_0/points = PackedVector2Array(-8, -8, 8, -8, 8, 8, -8, 8)
```

Add that second line, with the tile's own `column:row`, to make a tile block. Delete it to
make the tile walkable. A tile only works if its `column:row/0 = 0` line exists. When a map
uses a tile that the TileSet hasn't registered, `load_map()` registers it while the game
runs, but that tile has no collision until you add it here.

### Adding a tile or a map

- **New art in the tileset image:** in the TileSet panel's **Setup** tab, click the new
  tile to create it, then paint its collision as described above.
- **A new map:** make a `TileMap` scene in `Map/` and set its **Tile Set** to
  `res://resources/terrain_tileset.tres`, not a new TileSet. That way the map you paint
  uses the same collision. Maps play in the order listed in **Map Order** on
  `resources/scene_paths.tres` (Grassy, Desert, Water, then Dungeon). Add a new map's file
  name there; a map that isn't listed plays after the listed ones, by file name. Any cell inside the map's
  rectangle that you leave empty can't be walked on.
- **Where the treasure chest goes on a map:** add a `Marker2D` child named
  `ChestSpot` to the map scene and drag it onto a cell. The chest goes on the cell the
  marker is in. A map without one keeps the chest at its default spot in
  `scenes/main.tscn`. `Water_Map` has one at the foot of the big tree.
- **A map's own enemies (the dungeon boss):** drop an enemy scene, such as
  `scenes/enemies/boss_2.tscn`, into the map scene as a child and drag it onto a cell. A map
  with its own enemies fights only those, starting on the cells they were placed on; the
  battle scene's default Enemy and Enemy2 are left out. A map without any keeps the defaults.
  The boss (`scripts/core/boss_unit.gd`) uses `character/Boss_2.png`: two sets of four
  frames (down, left, up, right) that it switches between, faster in each stage. Its base
  stats are in `resources/boss2_stats.tres` (16 HP, 3 attack, 1 defence, moves 3).
- **The boss fight's stages and attacks:** the boss fights in three stages, set as
  **Phases** on `scenes/enemies/boss_2.tscn`. Each phase (`BossPhase`) starts once the boss's
  HP falls to its **Hp Percent**, adds its attack/defence/move bonuses, and lists the attacks
  it can use, best first. The attacks (`BossAttack`) are in `resources/boss_attacks/`:

  | Stage | Starts at | Bonus | Attacks, best first |
  |---|---|---|---|
  | 1 | 16 HP | — | CLAW |
  | 2: ENRAGED | 10 HP (66%) | +1 attack | DARK BOLT, CLAW |
  | 3: FINAL FORM | 5 HP (33%) | +2 attack, +1 move | QUAKE, DRAIN, DARK BOLT, CLAW |

  | Attack | Range | Damage | Notes |
  |---|---|---|---|
  | CLAW | 1 | attack − player's defence | sword swing |
  | DARK BOLT | 2–4 | attack − 3, ignores defence | magic burst on the player; then rests 1 turn |
  | QUAKE | 1–2 | attack − 2, ignores defence | rests 2 turns |
  | DRAIN | 1–3 | attack − 1 − player's defence | heals the boss half the damage; rests 1 turn |

  Each boss turn it uses the first attack of its stage that reaches the player and isn't
  resting. If none does, it walks toward the player and tries again. A new stage and each
  attack are announced in the dialogue box.
- **How close the camera zooms on a map:** select the map's root node and, in the
  Inspector, use **Add Metadata** to add `view_cells` as a `Vector2`. It sets the columns
  and rows to keep on screen, and smaller numbers zoom in closer. A map without it uses
  the camera's default, `Vector2(10, 8)` on the battle scene's `Camera2D`, which is 5×.
  `Water_Map` uses `Vector2(10, 6)`, which is 6×, to show off its animated water.
- **Backdrops and decoration in a map:** any other node you add to a map scene, such as a
  `ColorRect` behind the tiles or a `Sprite2D`, is shown in the battle in the same place.
  It keeps its own `z_index`, so `-1` draws behind the tiles. `Water_Map` has a
  Game Boy-green `ColorRect` behind its tiles, which shows through the transparent pixels
  of the cliff and canopy tiles.

### Checking a change

Play the game (F5) and move the cursor over the changed tile:
- A solid tile never shows up in the movement path, and clicking it doesn't move the
  player.
- Enemies walk around it.
- A walkable tile can be stepped on again.
- Make sure every map still has a route between the player and the enemies. A solid tile
  that seals off part of the board can make a map impossible to win.
