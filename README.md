# Game Boy Tactics

A turn-based, grid tactics game for the original Game Boy, written in C with
[GBDK-2020](https://github.com/gbdk-2020/gbdk-2020). It runs on real hardware,
in any Game Boy emulator, and in the browser.

You move a hero around a grid with A* pathfinding and fight enemies through a
MAGIC / ATTACK / END battle menu. The game has HP, ATK, DEF and MP stats, a
turn loop with simple enemy AI, win/lose screens, fade transitions and chiptune
music.

Each battle is fought on a map picked at random from the maps in `src/Maps/`.
Rocks, trees and other solid tiles block movement, and both the player's
pathfinding and the enemy AI route around them. When a round ends, a
full-screen illustration is shown for 7 seconds. Win, and the next round
starts straight away on a new random map; lose, and it's back to the title.

The `godot-tactics/` folder holds a Godot version of the same game, which was
used to prototype the battle system before porting it to C.

## Controls

| Button | On the grid | In the battle menu |
|---|---|---|
| D-pad | Move the cursor | Choose MAGIC / ATTACK / END |
| A | Walk to the cursor (up to 4 cells) | Confirm |
| B | Show or hide the status message | — |
| SELECT | Open the battle menu | Close the battle menu |

On the title screen, use the D-pad and A to pick **START**.

## Requirements

| Tool | Used for | Notes |
|---|---|---|
| [GBDK-2020 4.5.0](https://github.com/gbdk-2020/gbdk-2020/releases) | Compiling the ROM | Install it to `~/gbdk` on macOS or `/opt/gbdk` on Linux. Those are the paths the `Makefile` expects. |
| [mGBA](https://mgba.io) | Running the ROM | On macOS, `build.sh` looks for `/Applications/mGBA.app`. On Linux, it runs `mgba-qt`. |
| `npm`, `7z`, `python3` | Web build only | Used to download the browser emulator and serve the page locally. |

`png2asset` and `mod2gbt` are already included in `src/` for macOS (Apple
Silicon) and Linux (x86-64), so you don't need to install them separately.

## Building

```sh
./build.sh          # build the ROM and open it in mGBA
./build.sh web      # build the ROM and serve the browser version at http://localhost:8000
./build.sh all      # both
```

`build.sh` runs `make` and then launches the game. To compile only:

```sh
make                # produces my_game.gb
make clean          # removes build output
```

The ROM is built by `src/Makefile` (the root `Makefile` runs it and copies the
ROM up), so `make -C src` works on its own too. It converts the song to
`src/output.c` whenever `src/video_demo.mod` changes.

## Working with assets

All commands below are run from the project root. Use the `png2asset` and
`mod2gbt` copy for your system:

| System | png2asset | mod2gbt |
|---|---|---|
| macOS (Apple Silicon) | `src/png2asset.mac-arm64` | `src/mod2gbt.mac-arm64` |
| Linux (x86-64) | `src/png2asset.linux-x86_64` | `src/mod2gbt.linux-x86_64` |

The examples use the macOS names.

### Images → C

`png2asset` turns a PNG into a `.c` / `.h` pair that the game can load. The
end-of-battle illustration is converted like this:

```sh
src/png2asset.mac-arm64 src/Art/Defeated_illustration_final.png \
    -o src/Art/Defeated_illustration_final.c -map -bpp 2 -max_palettes 1 -noflip -b 3
```

`-b 3` puts the image in ROM bank 3, next to the code that shows it
(`src/Art/defeated_screen.c`). Bank 0 doesn't have room for it.

Images must follow the Game Boy's limits, or the conversion will be wrong:

- **4 colors in total.** Each 8×8 tile can use at most 4 colors, and with
  `-max_palettes 1` the whole image shares one 4-color palette. In Aseprite,
  set **Sprite → Color Mode → Indexed** with a 4-color palette before
  exporting.
- **No more than 256 unique 8×8 tiles** in one background image. A full screen
  is 360 tiles, so a full-screen illustration needs repeated or blank tiles.
- **Always pass `-noflip` for backgrounds.** Without it, png2asset saves tiles
  by reusing mirrored copies. The original Game Boy can't mirror background
  tiles, so those tiles would show up flipped in the game.

If `png2asset` prints any `Error:` or `Warning:` lines, fix the image and
convert it again. Then add the new `.o` file to `OBJS` in `src/Makefile`.

### Battle tileset and maps

The battle map is built from 16×16 tiles drawn in
[GBTD](http://www.devrs.com/gb/hmgd/gbtd.html) (`tiles/gameboy_tiles.gbr`) and
laid out in [GBMB](http://www.devrs.com/gb/hmgd/gbmb.html):

1. **Tileset:** in GBTD, export `gameboy_tiles.gbr` as a GBDK C file to
   `src/tileset.c`, with the label `Tileset`, from tile 0 to your last tile.
2. **Collision:** mark each tile solid or walkable in
   `src/Maps/tile_atlas.c`.
3. **Maps:** in GBMB, build a 10 × 9 map and export it as a GBDK C file to
   `src/Maps/<name>.c` (1 plane, 8 bits). The build adds every map in
   `src/Maps` to the random map pool automatically.

See [src/Maps/README.md](src/Maps/README.md) for how collision and random
selection work, and the memory limits.

#### Map size: always 10 × 9

Every map must be **10 tiles wide and 9 tiles tall**. The Game Boy screen is
160 × 144 pixels and each map tile is 16 × 16, so one screen is
160 ÷ 16 = 10 tiles across and 144 ÷ 16 = 9 tiles down. The battle grid is
exactly one screen. A 10th row would sit below the bottom edge, where it
can't be seen or walked on.

Set the size in GBMB's **map properties** (width 10, height 9) **before**
you start drawing. The export dialog doesn't change the size, and shrinking a
finished map later cuts off its bottom row.

#### GBMB export settings

Use **File → Export to** with these settings for every map:

| Setting | Value | Why |
|---|---|---|
| Type | GBDK C file (*.c) | |
| Filename | `src/Maps/<name>.c` | Every map in `src/Maps` is used automatically. Keep the `.h` file GBMB writes next to it; the build reads the label from it. Don't name a map `maps` or `tile_atlas`. |
| Label | any name, e.g. `Forest` | This becomes the C array name. It doesn't have to match the filename (`Forest.c` can hold `Forest_1[]`), but every map needs a different label. Use letters, digits and `_` only. |
| Bank | 0 | |
| Plane count | **1 plane (8 bits)** | "0.5 plane (4 bits)" can only store tiles 0–15, so tile 16 and up would be saved as the wrong tile without any warning. |
| Plane order | Tiles are continues | |
| Tile offset | 0 | |
| Split data | off | |

GBMB saves these settings in each `.gbm` file, so set them once per map.

#### Checking an export

The comment at the top of the exported `.c` file should say:

```
   Map size      : 10 x 9
   Plane count   : 1 plane (8 bits)
```

The build catches a map of the wrong size and stops with an error that names
it:

```
error 195: Size of array 'Forest_must_be_10x9_tiles' is negative
```

A 4-bit export isn't caught automatically, so check the **Plane count** line
yourself.

### Music

The song is `src/video_demo.mod`. Edit it in
[OpenMPT](https://openmpt.org) using its Game Boy template, then run
`./build.sh`. The build converts it with `mod2gbt`, which writes `src/output.c`.

### Tiled maps (not used by the battle)

`python_helpers/tiled_to_gbdk.py` converts a map exported from
[Tiled](https://www.mapeditor.org) as JSON into a C array. The battle uses
GBMB maps instead (see above).

```sh
python3 python_helpers/tiled_to_gbdk.py map.json level1
```

## ROM banks and art files

The ROM (`src/my_game.gb`) is 64 KB: four 16 KB banks. Bank 0 is always
readable; banks 1-3 share one window, so code in one of them can't read data
in another. Usage (`romusage src/my_game.map -g`, from GBDK's `bin/`):

| Bank | Used | Free | What's in it |
|---|---|---|---|
| 0 | 11,755 B (72%) | 4,629 B | Start-up, music player, sound effects, fades, the map list and every map's atlas, map data and tileset (the battle code and the tile-animation interrupt read them directly), the UI art |
| 1 | 15,700 B (96%) | 684 B | The battle: `battle/battle.c`, grid, pathfinding, units, menus, dialogue strip, sword swing, magic burst |
| 2 | 12,512 B (76%) | 3,872 B | The title screen and its art; the songs (`sounds/*.mod`) |
| 3 | 11,103 B (68%) | 5,281 B | All sprite art (`src/characters/sprite_art.c`), the story (`Dialogue/`) and narration box, the boss's rules (`battle/boss.c`), the end screen |
| Work RAM | 3,136 of 4,096 B (77%) at 0xC000 | 960 B | Variables |

Where each GBTD / GBMB export ends up (paths under `src/`; more in
[src/README.MD](src/README.MD)):

Export every GBTD / GBMB file with **Bank 0**, and keep it that way: where
it ends up is set by the code, not the export.

- A file that is `#include`d into a code file goes in that code file's bank
  (its `#pragma bank`). An export with a bank of its own would clash with it.
- A map or map tileset compiled on its own must stay in bank 0, where the
  battle code reads it.
- Every array is `const`, so it stays in ROM. An export written as
  `unsigned char X[]` (without `const`) is copied into work RAM at start-up
  as well, which there's little of: add `const` to it, in its `.h` too.

| Export | From | Built by | Ends up in |
|---|---|---|---|
| `characters/tileset.c` | `tiles/gameboy_tiles.gbr` | itself | bank 0 |
| `Maps/Map_1.c`, `Maps/Grass.c`, `Maps/Desert2.c` | GBMB maps on `gameboy_tiles.gbr` | themselves | bank 0 |
| `Maps/waterfall_tiles/Waterfall.c` | GBMB map on `tiles/Waterfall_tiles.gbr` | itself | bank 0 |
| `Maps/waterfall_tiles/Waterfall_tiles.c` | `tiles/Waterfall_tiles.gbr` | itself | bank 0 |
| `characters/Waterfall_Tileset.c` | `tiles/waterfalls_tiles.gbr` | itself | bank 0 |
| `Maps/Dungeon/Dungeon_Map.c` | `maps/Dungeon_Map.gbm` | itself | bank 0 |
| `Maps/Dungeon/Dungeon_Tiles.c` | `tiles/Dungeon_tileset.gbr` | itself | bank 0 |
| `levels/level1.c` | GBMB map on `gameboy_tiles.gbr` | itself | bank 0 |
| `UI/UI.c` (battle menu panel) | `UI/UI.gbm` | itself | bank 0 |
| `UI/UI tiles/UI_tiles.c` | `tiles/UI_tiles.gbr` | `UI/ui_art.c` | bank 0 |
| `UI/selector highlight tiles/selector.c` | `tiles/selector_UI_tiles.gbr` | `UI/ui_art.c` | bank 0 |
| `UI/pointer tiles/PointerSprites.c` | `tiles/pointer_tiles.gbr` | `UI/ui_pointer.c` | bank 0 |
| `UI/dialogue_ui/DialogueBox.c` | GBMB map on `tiles/UI_tiles.gbr` | `UI/dialogue.c` | bank 1 |
| `characters/player.c` | `tiles/player.gbr` | `characters/sprite_art.c` | bank 3 |
| `characters/Enemy1.c` | `tiles/Enemy1.gbr` | `characters/sprite_art.c` | bank 3 |
| `characters/boss_1.c` | `tiles/boss_1.gbr` | `characters/sprite_art.c` | bank 3 |
| `characters/Boss_2.c` | `tiles/Boss_2.gbr` | `characters/sprite_art.c` | bank 3 |
| `characters/Magic_1_fx.c` | `tiles/magic_fx_1.gbr` | `characters/sprite_art.c` | bank 3 |
| `weapons/weapons.c` | `tiles/weapons.gbr` | `characters/sprite_art.c` | bank 3 |
| `UI/NarrationUI/NarrationUI.c` | `UI/NarrationUI.gbm` | `UI/NarrationUI/narration.c` | bank 3 |
| `UI/SettingsUI.c`, `UI/writerUI/WriterUI.c`, `weapons/treasure_chest.c` | `UI/SettingsUI.gbm`, `UI/WriterUI.gbm`, `tiles/treasure_chest.gbr` | not used yet | not in the ROM |

## Project layout

```
src/
  main.c            title screen → battle → back to the title
  battle/           turn loop, combat and enemy AI
  Maps/             battle maps (GBMB), tile collision atlas, random map picker
  grid/             grid, cursor, path highlight and cell collision
  pathfinding/      A* search
  characters/       player and enemy units, stats and animation
  weapons/          sword swing effect
  UI/               battle menu, status messages, text and pointer
  titlescreen/      title screen
  tileset.c         battle tileset (GBTD export of tiles/gameboy_tiles.gbr)
  Art/              end-of-battle illustration and the code that shows it
  levels/           older map data (not used by the battle)
  fade.c, music.c   screen fades and music playback (GBT Player)
aseprite/, art/, krita/   source artwork
tiles/, maps/, levels/    tile and map files for GBTD / GBMB
web/                      browser version (EmulatorJS)
godot-tactics/            Godot version of the game
python_helpers/           conversion scripts
```
