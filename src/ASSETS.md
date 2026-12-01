# Assets

The game's code and art in this folder are the author's own work, except:

| What | Where | License |
|---|---|---|
| GBT Player (music playback), by Antonio Niño Díaz | `gbt_player*`, `mod2gbt.*` | BSD 2-Clause, stated in [`gbt_player.h`](gbt_player.h); project: https://github.com/AntonioND/gbt-player |
| GBDK-2020 libraries, linked into the ROM | installed by `environment/Dockerfile` | GPLv2 with linking exception and others: https://github.com/gbdk-2020/gbdk-2020/tree/develop/licenses |
| GBDK-2020 `png2asset` (asset conversion tool, not shipped) | `png2asset.*` | https://github.com/gbdk-2020/gbdk-2020/tree/develop/licenses |

## Web player (gamerl build only)

The playable web build wraps the ROM in **binjgb** by Ben Smith (MIT,
https://github.com/binji/binjgb), whose page and stylesheet come from GB Studio
(MIT, https://github.com/chrismaltby/gb-studio). They are downloaded by
`environment/Dockerfile` and not stored in the repository.
