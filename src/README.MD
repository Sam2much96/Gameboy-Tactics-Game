## Music

The songs are the `.mod` files in `sounds/`. Edit one with the Game Boy
template mode in OpenMPT (GBT Player: channels 1-2 pulse, 3 wave, 4 noise).
`make` converts every `.mod` in `sounds/` with mod2gbt.

The playlist is `PLAYLIST[]` in `sounds/Sounds.c`, in the order the songs
play. The next song starts whenever the scene changes (the title screen,
each battle round, the end screen) and whenever a song finishes; after the
last song it goes back to the first. To add a song, put its `.mod` in
`sounds/` and add a line for it to `PLAYLIST[]`. A song should end without
a `Bxx` jump back, or it never finishes.

## Hit sound

Every hit on the player or an enemy plays a noise-channel sound
(`sounds/sfx.c`, called from `unit_take_damage()` in `characters/unit.c`).
Its register values (NR41-NR44, how long it keeps channel 4 from the music,
and a second NR43 value it drops to) are the `HIT_SFX_*` defines in
`sounds/sfx.h`, which also explains each register's bits. The same values
are in WRAM as `hit_sfx` (address: `_hit_sfx` in `my_game.noi`), so they can
be watched and changed in mGBA's Tools > Memory viewer while the game runs.

## Map sounds

A map can have a background sound on the noise channel (`ambient` in its
atlas, `Maps/maps.h`). The waterfall map has one: rushing water,
`waterfall_sfx` in `Maps/waterfall_tiles/waterfall_sfx.h`, whose
`WATERFALL_SFX_*` defines set its registers, and which is also in WRAM
(`_waterfall_sfx` in `my_game.noi`) to change while the game runs. It holds
the noise channel the whole round, so the song's drums are silent on that
map; a hit interrupts it, and it stops when the round ends.

## Dialogue

The story is `Dialogue/Dialog.ink`, the same ink file the Godot version
reads. `make` converts it to C with `Dialogue/ink2c.py` whenever it changes
(into `Dialogue/dialog_data.c/.h`, which aren't committed), and
`Dialogue/dialog.c` plays it like Godot's `ink_story.gd`: `dialog_start()` a
knot, then `dialog_next()` gives each line with `{player_name}` filled in,
or a tag such as `# ask_name` (see `Dialogue/dialog.h`). The converter stops
the build with the line number if a line uses an undeclared variable,
diverts to a knot that doesn't exist, or has non-ASCII text. The GB font
only has letters, digits, `/` and `,`; other punctuation shows as a space.

## Narration

The story is told in the NarrationUI box (`UI/NarrationUI/NarrationUI.c`,
drawn by `UI/NarrationUI/narration.c`), as in the Godot version:

- when a map's battle begins: its knot, listed by map in `MAP_STORY[]` in
  `Maps/maps.c` (Grass: `grassy_map`, Map_1: `desert_map`, the waterfall:
  `water_map`; the dungeon's `dungeon_map` is listed for when its map is
  added);
- `game_over` when the player falls, after the defeat flashes;
- `game_won` when the last map in `Maps/order.txt` is won.

Each line types out with a tick sound (`TEXT_SFX_*` in `sounds/Sounds.h`); A
shows the whole line, then A goes on to the next. The units are hidden while
the box is up. A tag line stops the box until whoever is playing the knot
has dealt with it: the intro opens the name entry on `# ask_name` (see "The
intro and the name entry"); battles have no tags and carry on.

## The dungeon boss

The 4th map, `Maps/Dungeon/`, is a walled room (its `atlas.c` makes the
walls solid) where only the boss, `characters/Boss_2.c`, fights. Its rules
come from the Godot version's `boss_unit.gd`, `boss_phase.gd`,
`boss_attack.gd`, `boss_2.tscn` and the `boss_attacks` resources, and live in
`battle/boss.c` (the numbers) and `boss_turn()` in `battle/battle.c` (the
turn):

| Stage | From HP | Bonus | Attacks, best first |
|---|---|---|---|
| 1 | 100% | | CLAW |
| 2, "STAGE 2: ENRAGED" | 66% | ATK +1 | DARK BOLT, CLAW |
| 3, "STAGE 3: FINAL FORM" | 33% | ATK +2, move +1 | QUAKE, DRAIN, DARK BOLT, CLAW |

Each turn it uses the first attack that reaches the player and isn't
recharging, or walks closer (3 cells) and tries again. CLAW is a sword
swing; DARK BOLT, QUAKE and DRAIN play the magic burst on the player. The
boss switches between its two sets of frames faster in each stage.

## Camera shake

Every weapon or magic hit on the player or an enemy shakes the view, as the
Godot version's `CameraShake` (`scripts/Camera/camera_shake.gd`) does for its
spell bursts: up to 3 pixels, easing to nothing over 0.35 s, a new jump
every 0.03 s (`grid_shake()` in `grid/grid.c`, started from
`unit_take_damage()` with the hit sound). Only an offset moves, added to the
background scroll and to every sprite's position, so the camera settles back
exactly where it was; the battle menu and narration box (the Window layer)
stay still. The numbers are `SHAKE_STRENGTH`, `SHAKE_FRAMES` and
`SHAKE_INTERVAL` in `grid/grid.c`.

## Magic burst

`weapons/magic_fx.c` plays `characters/Magic_1_fx.c`'s 6 frames on whoever a
magic attack hits: the enemy the player's MAGIC targets, or the player when
the boss uses a burst attack. The GB art is 8×8, so it's drawn in the middle
of the target's cell, and the target is hidden while it plays (the GB would
otherwise draw the unit over it).

## The intro and the name entry

START (or CONTINUE) on the title plays the story's `intro` knot in the
narration box, as the Godot version's `name_entry.tscn` does. When it reaches
`# ask_name`, the box steps aside and the writer keyboard
(`UI/writerUI/name_entry.c`, drawn on `UI/writerUI/WriterUI.c`) asks for the
player's name:

| Button | Does |
|---|---|
| D-pad | Move the hand (left / right wrap round a row, up / down between the top and bottom rows) |
| A | Type the letter, or finish on END |
| B | Delete the last letter |
| START | Finish |

The name is at most 8 letters and becomes the story's `{player_name}`, so
every narration after it uses it ("ARIA WIPES THE SWEAT AWAY"); finishing
with nothing typed keeps "Hero". Then the intro goes on and the first battle
starts. The keys are capitals only: the Game Boy font has no lowercase, so
Godot's lowercase rows are left out.

## Settings

SETTINGS on the title screen opens the settings screen
(`UI/settings_screen.c`, drawn on `UI/SettingsUI.c`), as in the Godot
version's `settings.tscn`:

| Row | Control | Does |
|---|---|---|
| MUSIC | A | Song on / off. Off, the song stands still and is silent. |
| SFX | A | Sound effects on / off (the GB's own addition). |
| GAME SPEED | LEFT / RIGHT | 0.5x to 2.0x in steps of 0.1. Speeds up or slows down the battle (walking, attacks, messages, narration), as Godot's `Engine.time_scale` does; the music keeps its tempo. |
| BACK | A or B | Back to the title. |

The values are in `game_settings.c` and are saved in the cartridge's
battery-backed RAM whenever they change, so they survive switching off: 8
bytes at 0xA000 (a `GBTS` signature, music, sound effects, game speed and a
checksum), read back at start-up; a save that doesn't check out is ignored
and the defaults are used. For this the ROM is built as an MBC1 + RAM +
battery cartridge with 8 KB of RAM (`-Wl-yt3 -Wl-yo8 -Wl-ya1` in the
Makefile). An emulator keeps that RAM in a save file next to the ROM
(`my_game.sav` in mGBA); delete it to get the defaults back. More in the
project README, "Saving and the cartridge type".

## Treasure chest

Every map has one treasure chest (`weapons/chest.c`, art from
`weapons/treasure_chest.c`), as in the Godot version's `treasure_chest.gd`.
Walking onto or across it tries to open it:

- MP not full: it opens, refills the player's MP and stays open (empty) for
  the rest of the battle: "MP REFILLED";
- MP already full: it stays shut, so it's still there for later: "CANNOT
  OPEN".

Its cell is `chest` in each map's atlas: (2,1) on the desert and grass maps
(Godot's spot in `main.tscn`), (10,5) in the waterfall's tree roots, (8,1)
in the dungeon. Godot's spots on its own water and dungeon maps are walls or
the tree on the GB maps, so those two are new.

## ROM banks

The ROM is 128 KB: eight 16 KB banks. Bank 0 is always readable; banks 1-7
share one window at 0x4000-0x7FFF, so code in one of them can't read data
in another (a `BANKED` function switches the bank for its call). Usage
(`romusage my_game.map -g`, from GBDK's `bin/`):

| Bank | Used | Free | What's in it |
|---|---|---|---|
| 0 | 13,599 B (83%) | 2,785 B | Start-up, settings (`game_settings.c`), music player, sound effects, fades, A* pathfinding, the map list and every map's atlas, map data and tileset (the battle code and the tile-animation interrupt read them directly), the UI art |
| 1 | 15,003 B (92%) | 1,381 B | The battle: `battle.c`, grid, units, menus, dialogue strip, sword swing, magic burst, treasure chest |
| 2 | 13,754 B (84%) | 2,630 B | The title screen and its art, the settings screen; the songs (`sounds/*.mod`) |
| 3 | 11,312 B (69%) | 5,072 B | All sprite art (`characters/sprite_art.c`), the story (`Dialogue/`) and narration box, the boss's rules (`battle/boss.c`), the end screen |
| 4 | 1,708 B (10%) | 14,676 B | The story's intro and the name entry (`UI/writerUI/name_entry.c`, with the `WriterUI` map) |
| 5-7 | 0 B | 16,384 B each (48 KB) | Free: room for the map generator, multiplayer and more |
| Work RAM | 3,157 of 4,096 B (77%) at 0xC000 | 939 B | Variables |
| Cartridge RAM | 8 bytes of 8 KB, battery-backed | | The saved settings (`game_settings.c`) |

Bank 1 is nearly full: new battle code needs something moved out first
(data to bank 0 or 3, or rules into a bank-3 file with `BANKED` functions,
as `battle/boss.c` does).

### Art files and their banks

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
