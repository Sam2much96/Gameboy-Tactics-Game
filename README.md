# Game Boy Tactics

A turn-based, grid tactics game for the original Game Boy, written in C with
[GBDK-2020](https://github.com/gbdk-2020/gbdk-2020). It runs on real hardware,
in any Game Boy emulator, and in the browser.

You move a hero around a grid with A* pathfinding and fight enemies through a
MAGIC / ATTACK / END battle menu. The game has HP, ATK, DEF and MP stats, a
turn loop with enemy AI, a boss fight, a told story, win/lose screens, fade
transitions, chiptune music and sound effects.

A new game starts with the story's intro, where the player types in their
name, which the story then uses. Then come four battles, one per map, in
order: the desert, the grass plains,
the waterfall and the dungeon. Each map's part of the story is told in a
narration box as its battle begins. Walls, rocks, trees and water block
movement, and both the player's pathfinding and the enemy AI route around
them; maps bigger than the screen scroll. Each map has a treasure chest
that refills the player's MP (it won't open while MP is full), and every
hit shakes the view. The dungeon
holds the boss, whose
fight changes as its HP drops. Win a battle and the next map starts; win the
dungeon and the story ends with `game_won`; lose and it ends with
`game_over`. Either way a full-screen illustration is shown for 7 seconds,
then it's back to the title.

The `godot-tactics/` folder holds a Godot version of the same game, which was
used to prototype the battle system before porting it to C. The GB version
follows it: the story, the boss and the narration box work the same way.

## Controls

| Button | On the grid | In the battle menu | In the narration box |
|---|---|---|---|
| D-pad | Move the cursor | Choose MAGIC / ATTACK / END | — |
| A | Walk to the cursor (up to 4 cells) | Confirm | Show the whole line, then the next line |
| B | Show or hide the status message | — | — |
| SELECT | Open the battle menu | Close the battle menu | — |

On the name entry screen, the D-pad moves the hand over the letters, A types
one (or finishes on END), B deletes the last one and START finishes; up to 8
letters.

On the title screen, use the D-pad and A to pick **START**, or **SETTINGS**
to switch the music and sound effects on or off and set the game speed
(LEFT / RIGHT on its slider, 0.5x to 2.0x; B or BACK to return). The
settings are saved on the cartridge's battery-backed RAM, which an emulator
keeps in a save file next to the ROM.

## Requirements

| Tool | Used for | Notes |
|---|---|---|
| [GBDK-2020 4.5.0](https://github.com/gbdk-2020/gbdk-2020/releases) | Compiling the ROM | Install it to `~/gbdk` on macOS or `/opt/gbdk` on Linux. Those are the paths the `Makefile` expects. |
| `python3` | Compiling the ROM | Converts the story (`src/Dialogue/Dialog.ink`) to C on every build where it changed. Also used by the web build. |
| [mGBA](https://mgba.io) | Running the ROM | On macOS, `build.sh` looks for `/Applications/mGBA.app`. On Linux, it runs `mgba-qt`. |
| `npm`, `7z` | Web build only | Used to download the browser emulator and serve the page locally. |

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
ROM up), so `make -C src` works on its own too. Along the way it converts
every song in `src/sounds/` with `mod2gbt` and the story with
`src/Dialogue/ink2c.py`, and lists the maps in `src/Maps/order.txt`.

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

### Battle maps

Maps are drawn in [GBTD](http://www.devrs.com/gb/hmgd/gbtd.html) (16×16
tiles) and laid out in [GBMB](http://www.devrs.com/gb/hmgd/gbmb.html). There
are two kinds:

- **A map on the shared tileset**: `src/Maps/<name>.c`, drawn with
  `tiles/gameboy_tiles.gbr`, exported to `src/characters/tileset.c` (label
  `Tileset`). Which tiles block is set in `src/Maps/tile_atlas.c`. The desert
  (`Map_1`) and the grass plains (`Grass`) are these.
- **A map folder**: `src/Maps/<dir>/` with one GBMB map, its own GBTD tileset
  (at most 32 tiles) and an `atlas.c` written by hand, which sets which tiles
  block, the start cells, animated tiles, a background sound and the enemies.
  The waterfall (`waterfall_tiles/`) and the dungeon (`Dungeon/`) are these.

The maps are played in the order `src/Maps/order.txt` lists them; a map it
doesn't list isn't played. See [src/Maps/README.md](src/Maps/README.md) for
the details.

#### Map size

A map is **10 × 9 tiles up to 32 × 32, and at most 320 tiles in all**. The
Game Boy screen is 160 × 144 pixels and each map tile is 16 × 16, so one
screen is 10 × 9 tiles; a bigger map scrolls (the waterfall is 17 × 16). The
320 limit is the grid and pathfinding memory.

Set the size in GBMB's **map properties** **before** you start drawing. The
export dialog doesn't change the size, and shrinking a finished map later
cuts off its bottom rows.

#### GBMB export settings

Use **File → Export to** with these settings for every map:

| Setting | Value | Why |
|---|---|---|
| Type | GBDK C file (*.c) | |
| Filename | `src/Maps/<name>.c`, or `src/Maps/<dir>/<name>.c` for a map folder | Keep the `.h` file GBMB writes next to it; the build reads the label from it. Don't name a map `maps` or `tile_atlas`. |
| Label | any name, e.g. `Forest` | This becomes the C array name. It doesn't have to match the filename, but every map needs a different label. Use letters, digits and `_` only. |
| Bank | 0 | The code decides the bank (see "ROM banks and art files"). |
| Plane count | **1 plane (8 bits)** | "0.5 plane (4 bits)" can only store tiles 0–15, so tile 16 and up would be saved as the wrong tile. |
| Plane order | Tiles are continues | |
| Tile offset | 0 | |
| Split data | off | |

GBMB saves these settings in each `.gbm` file, so set them once per map.
Then add the map's name to `src/Maps/order.txt`.

#### Checking an export

The comment at the top of the exported `.c` file should say:

```
   Plane count   : 1 plane (8 bits)
```

The build stops with an error that names the map if a map is the wrong size
(*"Size of array 'Forest_size_must_be_10x9_to_32x32' is negative"*), is a
4-bit export (*"is a 4-bit map"*), or is named in `order.txt` but doesn't
exist.

### Music and sound

The songs are the `.mod` files in `src/sounds/`. Edit them in
[OpenMPT](https://openmpt.org) using its Game Boy template (GBT Player:
channels 1–2 pulse, 3 wave, 4 noise). `make` converts every one with
`mod2gbt`. They play as a playlist (`PLAYLIST[]` in `src/sounds/Sounds.c`):
the next song starts on each new scene (the title, each battle, the end
screen) and when a song ends, so a song should end without a jump back to
its start. To add a song, put it in `src/sounds/` and add a line to
`PLAYLIST[]`.

Sound effects use the noise channel, taking it from the music while they
play: a hit whenever anyone takes damage, a tick as narration text types out,
and rushing water on the waterfall map. Their register values are the
`HIT_SFX_*`, `TEXT_SFX_*` and `WATERFALL_SFX_*` defines in
`src/sounds/sfx.h`, `src/sounds/Sounds.h` and
`src/Maps/waterfall_tiles/waterfall_sfx.h`, which explain each register.
They can also be changed while the game runs, in mGBA's memory viewer (see
[src/README.MD](src/README.MD)).

### Story

The story is `src/Dialogue/Dialog.ink`, the same [ink](https://www.inklestudios.com/ink/)
file the Godot version reads. Each map has a knot (`desert_map`,
`grassy_map`, `water_map`, `dungeon_map`), plus `game_won` and `game_over`.
The build converts it to C, so edit the `.ink` and rebuild. Keep lines short:
the narration box shows 15 letters a row, and the Game Boy font only has
letters, digits, `/` and `,`.

### Tiled maps (not used by the battle)

`python_helpers/tiled_to_gbdk.py` converts a map exported from
[Tiled](https://www.mapeditor.org) as JSON into a C array. The battle uses
GBMB maps instead (see above).

```sh
python3 python_helpers/tiled_to_gbdk.py map.json level1
```

## Saving and the cartridge type

The game saves the player's settings (music on/off, sound effects on/off and
game speed, from SETTINGS on the title screen) so they survive switching the
Game Boy off. Like a real cartridge with save games, it keeps them in
battery-backed RAM on the cartridge.

### Cartridge type

`src/Makefile` builds the ROM with these link flags, which set the cartridge
header GBDK writes into the ROM:

| Flag | Header byte | Value | Meaning |
|---|---|---|---|
| `-Wl-yt3` | 0x147 cartridge type | `0x03` | MBC1 + RAM + battery |
| `-Wl-yo8` | 0x148 ROM size | `0x02` | 128 KB: 8 banks of 16 KB |
| `-Wl-ya1` | 0x149 RAM size | `0x02` | 8 KB of cartridge RAM (1 bank), at 0xA000-0xBFFF |

The battery is what tells an emulator (or a flash cartridge) to keep the RAM
when the game is switched off. To grow the ROM further, raise `-Wl-yo8` to
`-Wl-yo16` (256 KB) or more; MBC1 allows up to 2 MB (`-Wl-yo128`).

### What is saved, and where

`src/game_settings.c` writes 8 bytes to the start of cartridge RAM
(0xA000) every time a setting changes, and reads them back once at start-up,
before the title screen:

| Offset | Bytes | Holds |
|---|---|---|
| 0 | 4 | `GBTS`, a signature |
| 4 | 1 | Music: 1 on, 0 off |
| 5 | 1 | Sound effects: 1 on, 0 off |
| 6 | 1 | Game speed in tenths: 5-20 (0.5x-2.0x) |
| 7 | 1 | A checksum of bytes 4-6 |

The RAM is switched on only while it's read or written (`ENABLE_RAM` /
`DISABLE_RAM`), which protects it if the power goes mid-write. When the
signature or checksum doesn't match, or a value is out of range (a new
cartridge, a blank save file, a save from another game), the saved bytes are
ignored and the defaults are used: music on, sound effects on, 1.0x. The
rest of the 8 KB is free for more saved data later, such as game progress.

### Save files in emulators

An emulator keeps the cartridge RAM in a save file:

| Emulator | Save file |
|---|---|
| mGBA | `my_game.sav`, next to the ROM |
| PyBoy | `my_game.gb.ram`, next to the ROM, when it's stopped with `stop(save=True)` |

Delete the save file to go back to the default settings. On real hardware,
the settings are kept as long as the cartridge's battery lasts (for a flash
cartridge, check it has a battery for its save RAM).

## ROM banks and art files

The ROM (`src/my_game.gb`) is 128 KB: eight 16 KB banks. Bank 0 is always
readable; banks 1-7 share one window, so code in one of them can't read data
in another. Usage (`romusage src/my_game.map -g`, from GBDK's `bin/`):

| Bank | Used | Free | What's in it |
|---|---|---|---|
| 0 | 13,599 B (83%) | 2,785 B | Start-up, settings (`game_settings.c`), music player, sound effects, fades, A* pathfinding, the map list and every map's atlas, map data and tileset (the battle code and the tile-animation interrupt read them directly), the UI art |
| 1 | 15,003 B (92%) | 1,381 B | The battle: `battle/battle.c`, grid, units, menus, dialogue strip, sword swing, magic burst, treasure chest |
| 2 | 13,754 B (84%) | 2,630 B | The title screen and its art, the settings screen; the songs (`sounds/*.mod`) |
| 3 | 11,312 B (69%) | 5,072 B | All sprite art (`src/characters/sprite_art.c`), the story (`Dialogue/`) and narration box, the boss's rules (`battle/boss.c`), the end screen |
| 4 | 1,708 B (10%) | 14,676 B | The story's intro and the name entry (`UI/writerUI/name_entry.c`, with the `WriterUI` map) |
| 5-7 | 0 B | 16,384 B each (48 KB) | Free: room for the map generator, multiplayer and more |
| Work RAM | 3,157 of 4,096 B (77%) at 0xC000 | 939 B | Variables |
| Cartridge RAM | 8 bytes of 8 KB, battery-backed | | The saved settings (`game_settings.c`) |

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
| `weapons/treasure_chest.c` | `tiles/treasure_chest.gbr` | `characters/sprite_art.c` | bank 3 |
| `UI/NarrationUI/NarrationUI.c` | `UI/NarrationUI.gbm` | `UI/NarrationUI/narration.c` | bank 3 |
| `UI/SettingsUI.c` | `UI/SettingsUI.gbm` | `UI/settings_screen.c` | bank 2 |
| `UI/writerUI/WriterUI.c` | `UI/WriterUI.gbm` | `UI/writerUI/name_entry.c` | bank 4 |

## Project layout

```
src/
  main.c            title screen → battles → back to the title
  battle/           turn loop, combat, enemy AI, the boss's turn (battle.c, boss.c)
  Maps/             the maps, their collision and enemies, the play order (order.txt)
  grid/             grid, scrolling camera, cursor, path highlight, animated tiles
  pathfinding/      A* search
  characters/       units, stats, animation, sprite art, the shared battle tileset
  weapons/          sword swing, magic burst, treasure chest
  UI/               battle menu, status messages, text, pointer, narration box, settings
                    screen, the intro and name entry (writerUI/)
  Dialogue/         the story (Dialog.ink) and the ink-to-C converter
  sounds/           songs (.mod), the playlist and sound effects
  titlescreen/      title screen
  Art/              end-of-battle illustration and the code that shows it
  levels/           older map data (not used by the battle)
  fade.c            screen fades
  game_settings.c   music / sfx / game speed settings, saved in cartridge RAM
  gbt_player*       music playback (GBT Player)
aseprite/, art/, krita/   source artwork
tiles/, maps/, UI/        tile and map files for GBTD / GBMB
sounds/                   song generator scripts and previews
web/                      browser version (EmulatorJS)
godot-tactics/            Godot version of the game
python_helpers/           conversion scripts
```
