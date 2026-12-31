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
the box is up. Tags such as `# ask_name` are skipped for now.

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

## Magic burst

`weapons/magic_fx.c` plays `characters/Magic_1_fx.c`'s 6 frames on whoever a
magic attack hits: the enemy the player's MAGIC targets, or the player when
the boss uses a burst attack. The GB art is 8×8, so it's drawn in the middle
of the target's cell, and the target is hidden while it plays (the GB would
otherwise draw the unit over it).

## Where things are in the ROM

Bank 0 holds the maps and tilesets (the battle code and the tile-animation
interrupt read them directly), bank 1 the battle code, bank 2 the title
screen and the music, bank 3 the sprite art (`characters/sprite_art.c`), the
story and the narration box, and the boss's rules.
