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
