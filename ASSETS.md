# Assets

Everything in this repository is the author's own work unless listed below: the
Game Boy tiles, sprites, maps, title and defeated-screen art (`art/`, `aseprite/`,
`tiles/`, `maps/`, `src/`), the music (`src/video_demo.mod`, and its rendering
`godot-tactics/Music/video_demo.ogg`), the UI images (`hand_*.webp`,
`godot-tactics/UI/`), and the font `godot-tactics/Fonts/TacticsPixel.ttf`.

## Third-party code in the game

| What | Where | License |
|---|---|---|
| GBT Player (music playback), by Antonio Niño Díaz | `src/gbt_player*`, `src/mod2gbt.*` | BSD 2-Clause, stated in [`src/gbt_player.h`](src/gbt_player.h); project: https://github.com/AntonioND/gbt-player |
| GBDK-2020 libraries, linked into the ROM | installed separately (see `README.md`) | GPLv2 with linking exception and others: https://github.com/gbdk-2020/gbdk-2020/tree/develop/licenses |
| GBDK-2020 `png2asset` (asset conversion tool, not shipped) | `src/png2asset.*` | https://github.com/gbdk-2020/gbdk-2020/tree/develop/licenses |

## Not part of the game

- `coverart refs/` and `tiles_ref/` are private reference images from other games; they are git-ignored and never committed.
- `make download-emulatorjs` (the `web/` page) fetches EmulatorJS, which is GPL-3.0; it is not committed.
