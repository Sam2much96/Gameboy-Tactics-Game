# Godot Tactics — Codebase Guide (read against the Game Boy build)

This document explains every script under `scripts/` by walking through what
it does and which part of the GBDK/C build in `src/` it corresponds to. Read it
alongside the actual files — it points at specific functions rather than
repeating their bodies.

## 1. How the two builds relate

`src/` is a real Game Boy ROM built with GBDK: a 15x15 grid tactics demo with a
d-pad cursor, A* pathfinding, a player animation state machine, a slide-in
battle menu, and a title screen — but its battle menu is an unfinished stub
(`main.c` has a literal `/* TODO: act on ui_menu_idx */`) and its enemy
(`struct GameCharacter enemy;` in `main.c`) is declared but never set up.

`godot-tactics/` re-implements the same systems in GDScript and then
**finishes the battle system for real** — HP/ATK/DEF/MP, an actual opponent,
a full turn loop, win/lose — since that's what GB never got around to. Where
GB is silent or incomplete, Godot had to make a design call; those calls are
called out explicitly below and in `## 8`.

Files are grouped by responsibility so related code sits together:

| Directory | Contents |
|---|---|
| `scripts/core/` | Grid, units and the shared helpers every scene uses (`TacticsGrid`, `Unit`/`PlayerUnit`/`EnemyUnit`, `UnitStats`, `UIPalette`, `ScenePaths`, `WeaponFx`, `InputActions`, `MenuCommands`) |
| `Dialogue/Dialog.ink` | The story, in ink: the intro (asks the player's name with `# ask_name`), one knot per map named after its file (`grassy_map`, `desert_map`, `water_map`, `dungeon_map`), `game_won` and `game_over`. Read by `InkStory` (`scripts/core/ink_story.gd`), a small reader for the ink used there (knots, lines, `{variable}`, `VAR`, tag lines, diverts), through the `Story` autoload (`scripts/core/story.gd`), which keeps `player_name` for the run. Exports include it via `include_filter`. |
| `UI/NarrationUI.tscn` + `scripts/ui/narration_ui.gd` | Narration box: `play_knot(knot, on_tag)` types each line out (font size 8, word wrap); Enter/Space/click finishes or advances. `BattleManager` plays each map's knot after the fade-in (battle paused meanwhile) `game_won` before GAME WON, and `game_over` after the player's defeat flashes, before GAME OVER. |
| `scenes/name_entry.tscn` + `scripts/title/name_entry.gd` | After START: plays the intro in the narration box, swaps to the writer at `# ask_name`, stores the name (END key) in `Story.player_name`, then starts the battle (`ScenePaths.name_entry_scene`). |
| `tools/font/build_font.py` | Builds `Fonts/TacticsPixel.ttf`, including its lowercase letters (4-pixel x-height, 2-pixel descenders). |
| `UI/WriterUI.tscn` + `scripts/ui/writer_ui.gd` | Name entry screen: a hand pointer (added by the script) points at the focused key, arrow keys/mouse move it, Enter/click types the key, Backspace deletes and the END key it adds calls `submit()`; the label shows the text, kept in the exported `text` and sent to `receivers` and the `text_changed`/`text_submitted` signals |
| `scripts/battle/` | The battle scene's turn loop and its helpers (`BattleManager`, `BattleSetup`, `BattleActions`, `EnemyAI`, `BattleOutcome`, `Combat`) |
| `scripts/Camera/` | World cameras (`BattleCamera`, which frames the whole board) and `CameraShake` (`camera_shake.gd`: a child of the `Camera2D` that shakes its `offset` on every `MagicFx` burst) |
| `scripts/ui/` | The shared WindowLayer panel bases and their concrete panels (`WindowPanel`, `SlidingPanel`, `UIPanel`, `DialogueUI`), plus the fade and result overlays |
| `scripts/title/` | The title scene's menu and mouse pointer |
| `scenes/` | All scenes (`main.tscn`, `title_screen.tscn`, `music.tscn`, `pointer.tscn`) |
| `resources/` | Data resources: unit stats (including ranges, magic and start cells), UI palette, scene paths and the shared `gameboy_theme.tres` theme |

`scripts/battle/combat.gd` holds pure battle queries. Movement, attack and
magic ranges/costs are per-unit `UnitStats` fields, so each .tres resource
controls its own unit without constants in the battle scripts.

## 2. File map

| Godot file | GB equivalent(s) | System |
|---|---|---|
| `scripts/core/tile_map.gd` (class `TacticsGrid`) | `src/main.c` (`grid[][]`, `handle_input()`, `draw_cursor()`, `init_overlay()`) + `src/pathfinding/astar.c` | Grid, cursor, pathfinding |
| `scripts/core/unit.gd` (class `Unit`) | `src/characters/player_character.c` (`struct GameCharacter`) | Shared base for any grid-bound character |
| `scripts/core/player_unit.gd` (class `PlayerUnit`) | `src/characters/player.c`, `player_anim.c` | Player movement + animation |
| `scripts/core/enemy_unit.gd` (class `EnemyUnit`) | `src/main.c`'s unused `enemy` variable | Opponent + simple AI (new — GB never built this) |
| `scripts/core/unit_stats.gd` (class `UnitStats`) | none — GB's numbers were hardcoded UI text, not data | `Resource` type backing the per-unit `.tres` files (stats, ranges, magic, start cell) — see `## 4` |
| `scripts/core/ui_palette.gd` (class `UIPalette`) | none | Code-driven UI colours (fade, button flash/rest, result backdrop), backed by `resources/ui_palette.tres` |
| `scripts/core/scene_paths.gd` (class `ScenePaths`) | none | Title/battle transition targets, backed by `resources/scene_paths.tres` |
| `scripts/battle/combat.gd` (class `Combat`) | none — GB never resolved combat | Pure static helpers: grid distance, nearest living enemy, enemy occupancy, defeat check |
| `scripts/core/input_actions.gd` (class `InputActions`) | none | Single definition of every custom input-action name used by gameplay; the key bindings themselves live in `project.godot` |
| `scripts/core/menu_commands.gd` (class `MenuCommands`) | none | Shared names for the battle-menu commands, so the button list and dispatcher cannot drift apart |
| `scripts/ui/window_panel.gd` (class `WindowPanel`) | none | Shared `TileMap` base for the two WindowLayer panels: matches the world camera's zoom and measures painted height in one place |
| `scripts/ui/sliding_panel.gd` (class `SlidingPanel`) | none | Shared slide-in/out animation and `opened`/`closed` signals for both WindowLayer panels |
| `scripts/core/weapon_fx.gd` (class `WeaponFx`) | none — GB has no attack VFX at all | Shared sword-swing effect for both sides' physical attacks — see `## 5b` |
| `scripts/ui/ui_panel.gd` (class `UIPanel`) | `src/UI/UI.c`, `ui_text.c`, `ui_pointer.c`, `main.c`'s `UI_ANIM_SHOWING`/`UI_ANIM_HIDING` | Tile-painted MAGIC/ATTACK/END panel — action buttons, stats display and menu toggle — see `## 5` |
| `scripts/ui/dialogue.gd` (class `DialogueUI`) | none — GB has no equivalent ambient status display | Short system announcements (e.g. move-range cap) + manual toggle, both slide from the bottom — see `## 5b` |
| `scripts/battle/battle_setup.gd` (class `BattleSetup`) | none | Battle-scene setup: discovers enemies and resolves overlapping start cells |
| `scripts/battle/battle_actions.gd` (class `BattleActions`) | none — GB never resolved combat | Player movement, ATTACK/MAGIC rules and action feedback |
| `scripts/battle/enemy_ai.gd` (class `EnemyAI`) | none — GB never built an enemy | Enemy-turn movement and attacks |
| `scripts/battle/battle_outcome.gd` (class `BattleOutcome`) | none | Win/lose presentation, result illustration and return to title |
| `scripts/battle/battle_manager.gd` (class `BattleManager`) | `src/main.c`'s stub battle-menu handling | Turn-state orchestrator: wires signals and delegates to the battle helpers |
| `scripts/core/treasure_chest.gd` (class `TreasureChest`) | — | The `Chest` sprite in `scenes/main.tscn`. When the player walks onto or across its cell, it refills MP and stays open for the rest of the battle ("MP REFILLED"), or stays shut if MP is already full ("CANNOT OPEN"). `BattleManager` announces the line once the walk ends. |
| `scripts/ui/fade_overlay.gd` (class `FadeOverlay`) | `src/main.c` (`fadeout()`, `fadein()`) | Screen transitions |
| `scripts/ui/result_screen.gd` (class `ResultScreen`) | none | Full-screen win/lose illustration shown before the return to the title screen |
| `scripts/title/title_screen.gd` | `src/titlescreen/titlescreen.c` (`run_titlescreen()`) | Title menu, keyboard/mouse selection |
| `scripts/title/title_screen_pointer.gd` (`scenes/pointer.tscn`) | `src/UI/ui_pointer.c` (`UIPointer`) | Mouse-following pointer — reused on the title screen *and* in `scenes/main.tscn`'s UI panel |
| `scenes/music.tscn` (pre-existing, untouched) | `src/gbt_player.c/.s` (tracker playback engine) | Background music |

`scenes/main.tscn` wires `scripts/core/tile_map.gd`, `scripts/core/unit.gd`/
`scripts/core/player_unit.gd`/`scripts/core/enemy_unit.gd`,
`scripts/ui/ui_panel.gd`/`scripts/ui/dialogue.gd` (both via `scripts/ui/sliding_panel.gd`
and `scripts/ui/window_panel.gd`), `scripts/core/weapon_fx.gd`, and
`scripts/battle/battle_manager.gd` together into the playable grid.
`scenes/title_screen.tscn` + `scripts/title/title_screen.gd` is the separate title scene.
Scene transitions are loaded from the `ScenePaths` resource
(`resources/scene_paths.tres`) rather than path literals in code. Art still lives in its existing per-kind folders (`character/` for
character/tile art, `weapons/` for weapon/item art, `art/` for title/result
illustrations, `UI/` for pointer images), while scripts are grouped under
`scripts/core/`, `scripts/battle/`, `scripts/Camera/`, `scripts/ui/` and `scripts/title/`,
scenes under `scenes/`, and data resources (the unit-stats `.tres` files,
`## 4`, plus `ui_palette.tres`, `scene_paths.tres` and `gameboy_theme.tres`)
under `resources/`.

## 3. Grid, cursor & pathfinding — `scripts/core/tile_map.gd`

**GB side:** `main.c` keeps a `Cell grid[GRID_SIZE][GRID_SIZE]` (15x15), moves
a cursor sprite with `handle_input()` (d-pad only, with `INPUT_DELAY` repeat),
and finds a route with `pathfinding/astar.c`'s hand-rolled heap-based A*
(`astar_find`), then shows it with `draw_path_tiles()`/`clear_path_tiles()`.

**Godot side (`TacticsGrid`):**
- Grid stays **10x10** (`GRID_SIZE`), not GB's 15x15 — kept as-is per an
  earlier decision to not change the pre-existing Godot grid size.
- `CELL_PX` and the cell → pixel conversion live only here. `grid_to_world()`
  and `board_size_px()` are static so `Unit` and `BattleCamera` share the
  same geometry instead of duplicating `* 16 + 8` or the board extent.
  `_ready()` also applies `CELL_PX` to this TileMap's `TileSet`, so the scene
  no longer carries a second copy of the cell size; `cell_size_px()` reads
  the TileSet's real value back for the camera.
- `_ready()` fills `BASE_LAYER` with the plain grass tile paint. Terrain
  variety was tried in an earlier Maps pass but removed by the user, so the
  board is currently uniform grassland in every battle.
- The board uses two TileMap layers: `BASE_LAYER` holds the grass and
  `OVERLAY_LAYER` holds the cursor/path highlight.
- `is_walkable()` is currently an in-bounds check only; the hook is kept so
  terrain types (water, walls, ...) can make specific cells solid later.
- The cursor is **one shared `cursor_cell`**, driven by *both* input paths
  (GB only has the d-pad):
  - Mouse: `_unhandled_input`'s `InputEventMouseMotion` branch calls
    `local_to_map(get_local_mouse_position())`.
  - Keyboard: `_process()` polls the `cursor_left/right/up/down` actions
    (`InputActions` constants, bound to the arrow keys in `project.godot`)
    every frame, with `CURSOR_REPEAT_DELAY` (0.16s) reproducing GB's
    `INPUT_DELAY` key-repeat feel via `_try_move_cursor()`.
- Confirming a destination — GB's A button — is the `confirm` action **or** a
  left mouse click (`InputEventMouseButton`, `MOUSE_BUTTON_LEFT`); a click
  sets the cursor and confirms in the same event, so it works even without a
  prior hover. Both paths emit the `confirm_pressed(cell)` signal;
  `battle_manager.gd` is the only listener and decides what to do with it
  (see `## 6`).
- Pathfinding uses Godot's built-in `AStarGrid2D` instead of porting GB's
  custom heap A*, with `diagonal_mode = DIAGONAL_MODE_NEVER` to keep the same
  4-directional movement. `compute_path_for(from, to, blockers, max_steps)`
  temporarily marks `blockers` (the other unit's cell) solid so units can't
  path through each other, mirroring what GB's `is_walkable()` callback plus
  its own occupancy logic would need to do. The optional `max_steps` cap is
  how both sides share one per-turn movement limit instead of each caller
  slicing the path itself.
- `show_path()` / `clear_path()` draw/erase `TILE_PATH` on `OVERLAY_LAYER`
  along the route — this is GB's `draw_path_tiles()`/`clear_path_tiles()`.
  `_redraw_overlay()` clears the whole overlay grid and redraws path + cursor
  tiles together,
  same blunt-but-simple approach the original (pre-rewrite) `tile_map.gd` used
  for its mouse-hover highlight.
- `input_enabled` is the equivalent of GB's `if (!ui_visible)` guard around
  grid input in `main()`'s loop — `battle_manager.gd` sets it `false` while the
  battle menu (`ui_panel.gd`, `## 5`) is open.
- `is_walkable()` returns true for every in-bounds cell today;
  `adjacent_cell_near()` and `find_free_cell()` use the same predicate, so
  adding terrain types later will also keep enemies and spawn placement off
  solid cells.
- `compute_path_for()` temporarily marks unit-occupied cells solid and then
  clears only the blockers it added, so a unit's own cell can't stay solid
  after the path is computed.

**Tile indices** (`TILE_GRASS`, `TILE_CURSOR`, `TILE_PATH`) are atlas
coordinates into `16x16_gameboy_tileset_1.png`, registered one-by-one in the
TileSet embedded in `scenes/main.tscn` (`N:0/0 = 0` lines — each `N` is an
atlas column that has to be explicitly registered before `set_cell()` can
use it). Current values: grass = (0,0), cursor = (9,0), path highlight =
(18,0). The image is a 450x64 sheet: row 0 is the original strip (columns
10–17 hold the window frames and menu hand that the 8x8 UI atlases cut, so
they are not registered as 16x16 tiles), and rows 1–2 are terrain tiles, all
registered so they can be painted. `magic_1_fx.png` (6 frames of 16x16) is
the MAGIC hit effect, played on the target by the `MagicFx` node.

**Maps and progression.** Each battle is fought on a map from `Map/` (the
folder is `maps_dir` in `resources/scene_paths.tres`): a TileMap scene cut
from the same tileset. The `LevelProgress` autoload lists the folder in
the order given by `map_order` in `resources/scene_paths.tres` (Grassy,
Desert, Water, then Dungeon; unlisted maps follow by file name) and remembers which map the run is on; START on the title
screen resets it to the first. `BattleManager._ready()` hands the current map
to `TacticsGrid.load_map()`, which paints it with its top-left cell moved to
(0, 0) and makes its extent the playable board (`board_size`). A map
can carry its own enemies as `EnemyUnit` children (`Dungeon_Map` holds the
`BossUnit` from `scenes/enemies/boss_2.tscn`); `load_map()` hands them over in
`map_enemies`, and `BattleManager._use_map_enemies()` fights only those in
place of the scene's default Enemy/Enemy2. The boss fights in stages:
`BossUnit.phases` (BossPhase resources on `boss_2.tscn`) raise its stats and
swap its attacks (BossAttack resources in `resources/boss_attacks/`) as its HP
drops, and `EnemyAI._boss_turn()` plays its turn: announce a new stage, then
use the first attack of the stage that reaches the player, walking closer
when none does. `Dungeon_Map` is three platforms over an abyss joined by
cobblestone bridges, with stone pillars in the way; cells a map
leaves empty are not walkable, and neither are tiles with a collision polygon
on physics layer 0 of `resources/terrain_tileset.tres` — the one TileSet the
battle grid and every map share. Which tiles block (water, cliffs, hedges, tree
trunks, crystals, bushes, cacti) is edited there, in the TileSet editor's
Paint > Physics Layer 0; `TacticsGrid.is_walkable()` reads it and the A* grid
marks those cells solid. The camera (`BattleCamera`) uses a fixed whole-number zoom from
`view_cells` (about 14 x 8 cells on screen) rather than fitting the board, and
follows the cursor and any walking unit (`Unit.stepped`), clamped to the
board's edge; it re-clamps on `board_changed`. Winning
a map that is not the last announces `MAP N OF M CLEAR` and reloads the battle
scene on the next map (`BattleOutcome.next_map()`); winning the last one plays
the GAME WON ending.

## 4. Characters — `scripts/core/unit.gd`, `scripts/core/player_unit.gd`, `scripts/core/enemy_unit.gd`

**GB side:** `player_character.c` defines `struct GameCharacter` (sprite IDs +
position only — no stats, since GB's UI numbers were hardcoded). `player.c`
sets up the player's four OAM sprite slots and assembles a 16x16 metasprite
from 8x8 GB tiles (`movegamecharacter()`). `player_anim.c` is a small state
machine: direction (`DIR_DOWN/LEFT/RIGHT/UP`) × state (`ANIM_IDLE/WALK/ATTACK`)
→ a GBTD tile index, applied to OAM via `player_anim_apply()`.

**Godot side:**
- `Unit` (base class, extends `Sprite2D`) is what `struct GameCharacter`
  *would* be if it needed real stats: `hp/max_hp`, `atk`, `def`, `mp/max_mp`,
  `grid_pos`, `faction`. Godot's `Sprite2D` already draws a 16x16 sprite
  natively, so none of GB's four-OAM-tile assembly (`movegamecharacter`,
  `spriteids[4]`) has an equivalent here — that plumbing existed on GB purely
  because the hardware can't otherwise show a 16x16 sprite. Also carries
  `play_defeat()` (new, no GB equivalent — GB's battle menu never resolved
  combat far enough to need a defeat animation): flickers `visible` off/on
  `DEFEAT_FLASH_COUNT` times, ends hidden. Lives here rather than on either
  subclass since both `PlayerUnit` and `EnemyUnit` need it —
  `BattleOutcome.finish()` (`## 6`) calls it on whichever unit just hit 0 HP.
- `PlayerUnit` (extends `Unit`) reimplements `player_anim.c`'s table as
  `DIR_FRAME` (a `Dir → hframe index` dict). **Important:**
  GB's own `WALK_FRAME_COUNT`/`ATTACK_FRAME_COUNT` are both `1`, and both
  point at the same `GBTD_IDLE_*` indices — i.e. GB doesn't actually have
  walk/attack animation frames yet, it just aliases idle. `PlayerUnit` does
  the same on purpose (frames 4–6 of the 7-frame sprite sheet are unused,
  reserved for when real walk/attack art exists on either build).
  - `walk_path()` is GB's `move_path_step` loop in `main()`'s `while(1)`:
    steps one grid cell at a time, using a `Tween` per step (`STEP_TIME =
    0.2s`, standing in for GB's `MOVE_DELAY = 12` frames at ~60fps) instead of
    a per-frame counter, since Godot has coroutines where GB has a state
    machine driven by `wait_vbl_done()`.
  - `play_attack()` and `face_towards()` don't have direct GB equivalents —
    GB's battle menu never got far enough to need them (see `## 6`).
- `EnemyUnit` (extends `Unit`) is the enemy GB *declared* (`struct
  GameCharacter enemy;` in `main.c`) but never initialized, drew, or gave
  behavior to. It reuses the same direction/step-tween pattern as
  `PlayerUnit` — just a facing frame, no idle/walk/attack split — since GB
  left nothing to mirror here beyond the bare character struct.
- **Stats are data, not code.** `PlayerUnit`/`EnemyUnit` no longer hardcode
  `max_hp`/`atk`/`def`/`max_mp`, their movement/attack/magic ranges or
  costs, or their starting cell — each has `@export var stats: UnitStats`,
  a custom `Resource` type (`scripts/core/unit_stats.gd`) preloaded from a
  standalone `.tres` file (`resources/player_stats.tres`,
  `resources/enemy_stats.tres`, `resources/enemy2_stats.tres`), and
  `_ready()` copies those fields into the real unit. The `.tres` files are
  plain text and editable directly — in the Inspector, a text editor, or
  any other process — without touching GDScript. `@export` also means a
  specific scene instance can override `stats` with a different resource
  via the Inspector; the second enemy uses `enemy2_stats.tres` this way so
  both enemies get distinct start cells. No GB equivalent — GB's numbers
  were hardcoded UI text (`ui_write_text()`), not a data structure at all.

## 5. Battle menu — `scripts/ui/ui_panel.gd`

**GB side:** `UI/UI.c` is a static 20x18 Window-layer tilemap for the panel
background. `UI/ui_text.c` draws characters onto the Window a cell at a time
(`ui_print`). `UI/ui_pointer.c`'s `UIPointer` is a reusable 16x16 sprite with
a two-frame "flash" animation (`pointer_anim_select`) used both here and on
the title screen. `main.c` slides the panel in/out one Window row per VBL
frame (`UI_ANIM_SHOWING`/`UI_ANIM_HIDING`) and writes MAGIC/ATTACK/END plus
static `HP 10` / `ATK 5` text once, via `ui_write_text()` — numbers that never
change because nothing was ever wired up to update them.

**Godot side:** this used to be two separate, duplicate systems —
`battle_menu.gd` (a code-built `Panel`, the only one actually wired into
combat) and `ui_panel.gd` (a hand-painted `TileMap` panel, closer to GB's real
Window-layer art but purely cosmetic). `battle_menu.gd` and its scene node
are now deleted; `scripts/ui/ui_panel.gd` owns the tile-painted panel and emits
`action_chosen`, while `BattleActions` owns the combat rules and
`BattleManager` forwards the signal. `WindowLayer/UI_Menu` is a real
`TileMap` painted with 8x8 tiles
cut from `16x16_gameboy_tileset_1.png` (`TileSetAtlasSource_efxa6`,
`texture_region_size = Vector2i(8, 8)`), with `Attack`/`Magic`/`End turn`
`Button`s laid out on top via a child `VBoxContainer`.

**Sizing & slide.** `WindowPanel._match_camera_zoom()` (shared base for this
panel and `DialogueUI`) sets the node's own `scale` to
match the active `Camera2D`'s zoom (derived by `BattleCamera` in
`scripts/Camera/battle_camera.gd` — ~`3.86` at the default 1152×648 viewport) —
needed because `WindowLayer` is a `CanvasLayer`, which renders in raw screen
pixels and ignores the camera's zoom entirely; without this the panel's 8x8
tiles would render at native size next to the zoomed-in grid and look tiny.
The slide then reads its own painted size back via
`SlidingPanel._panel_height()` / `WindowPanel._painted_height()`
(`get_used_rect().size * tile_set.tile_size`, scaled by the applied `scale.y`) so the distance always
matches whatever's actually drawn, and `menu_toggle` (or a left mouse
double-click, which only shows it; or a click/tap on the player's own cell,
which toggles it; or a click/tap off the open panel, which closes it — the
touch-screen controls) slides the whole node
— tiles and buttons together — between shown/hidden positions with a
`Tween`, mirroring `UI_ANIM_SHOWING`/`HIDING` as a plain slide rather than
GB's row-by-row reveal.

**Signals.** `SlidingPanel` (shared base for this panel and `DialogueUI`)
emits `opened` the instant SELECT is pressed (before the slide-in even
finishes, so nothing can happen mid-animation) and `closed` only once fully
hidden again. `UIPanel` adds `action_chosen(action: String)` when a button is
pressed. `battle_manager.gd` listens to all three: `opened`/`closed` suppress
grid input and refresh the stats display (`## 6`), while `action_chosen` is
forwarded to `BattleActions` to resolve combat — this is the wiring
`battle_menu.gd` used to own.

**Buttons.** `_buttons` (`$VBoxContainer/{Button,Button2,Button3}`) are
wired to `_on_option_pressed(index)`, one shared handler rather than three
separate ones, matched by index to `MenuCommands.ACTIONS` (`attack`,
`magic`, `end`) — the same constants `BattleManager` matches on.
Every press calls `_dialogue.announce(button.text)` — a direct sibling
reference (`$"../Dialogue_UI"`, `## 5b`) rather than routing through
`battle_manager.gd`, since all that's needed is the button's own display
text at the exact point it's pressed; the `action_chosen` action strings
don't literally match it anyway (`"end"` vs `"End turn"`). An earlier
version used `print_debug(button.text)` here, which only ever showed up in
the editor's Output panel, not in-game — this is what "connect the buttons
to print their names" turned into once that was pointed out. Also flashes
the button (`_flash_button()` tints it with the `UIPalette` click-flash
colour then eases back to its resting colour — a guaranteed-visible click
reaction regardless of theme, since
these are `flat = true` buttons) and emits `action_chosen`. **It does not
close itself unconditionally** — `close()` (inherited from `SlidingPanel`) is a
public method `BattleActions` calls only after an action actually succeeds
(see `## 6`); a failed attempt (out of range, not enough MP) needs to leave
the panel open so the player can pick something else, same as
`battle_menu.gd` originally did. (An earlier
version of this file *did* always close on any press — that was correct
only while the buttons had no real logic to fail; once real combat
resolution was wired in, "always close" would have hidden failure feedback.)
`open()` mirrors `close()` (guarded the same way: only acts if not already
open/mid-slide) and lets `BattleManager` show the panel programmatically
— used to auto-open it right after the player's move lands (`## 6`) instead
of only ever responding to a manual `menu_toggle` press.

**Keyboard navigation** is native Godot `Button` focus, not a hand-rolled
index/pointer system: the buttons' `focus_neighbor_top`/`focus_neighbor_bottom`
(wired directly in `scenes/main.tscn`) chain them together, so arrow keys move
focus and `ui_accept` (Enter/Space) activates whichever one has it —
`resources/gameboy_theme.tres` supplies the focus/pressed styling. `_on_slide_in_finished()` grabs
focus on the first button so this works immediately on open without a prior
Tab or click.

**Stats.** `update_stats()` is what `ui_write_text()`'s numbers *should*
have been if GB had wired them to real data. `_hp_label`/`_atk_label`/
`_def_label`/`_mp_label` are not built in code — they're `@onready`
references to hand-placed `Label`/`Label2`/`Label3`/`Label4` under a
scene-authored `VBoxContainer2` (a sibling of the buttons' own
`VBoxContainer`, both children of `UI_Menu`), which handles their layout
itself the same way the buttons' container already did. Short status lines
("OUT OF RANGE"/"NOT ENOUGH MP"/hit reports) all route through
`DialogueUI.announce()` (`## 5b`), so this panel no longer builds a second
message label in code at all.

There used to also be a separate `_hud`/`_result_label` (a sibling `Control`
holding a win/lose text label, shown via `show_result()`) — removed now that
`scripts/battle/battle_outcome.gd`'s `BattleOutcome.finish()` (`## 6`) reports the win/lose result
through the Dialogue UI instead (`dialogue.announce("GAME WON"/"GAME
OVER")`, `## 5b`), the same mechanism it already uses for per-hit combat
reports, rather than a second, separate result display. (There also used to
be a `_turn_label`/`set_turn_text()` showing "YOUR TURN"/"ENEMY TURN" on the
old `_hud` — removed earlier. `dialogue.gd`/`DialogueUI` briefly grew its
own equivalent turn label too — also removed; turn indication comes from the
UI buttons' own state, not a separate text label anywhere.)

**Input actions.** Every custom action (`menu_toggle`, `dialogue_toggle`,
`cursor_*`, `confirm`) is declared once in `project.godot`'s `[input]`
section, so it is available in every scene without runtime `InputMap` setup.
Scripts reference the names through `InputActions` (with `MenuCommands`
holding the Attack/Magic/End command ids), so handlers and the dispatcher
share one definition instead of repeating ad-hoc strings. `menu_toggle` is
bound to **Tab** — matching GB's SELECT conceptually. Tab is also
Godot's built-in focus-cycle key, and with real `Button` focus navigation
wired via `focus_neighbor_top`/`bottom` (above), a naively-handled Tab press
would let a focused button's focus-cycling swallow it at the engine level
before `menu_toggle` ever saw it, silently breaking the panel's close. The
fix: handle it in `_input()` rather than `_unhandled_input()`, and call
`get_viewport().set_input_as_handled()` when consumed. `_input()` fires
before Godot's own GUI/focus handling gets a chance to process the event, so
claiming it there first stops focus-cycling from ever seeing it — verified
directly: a focused button stays focused after this consumes Tab, instead of
cycling away as it would under `_unhandled_input`. (Two earlier attempts at
this — disabling button focus entirely, then moving the binding to M —
both got reverted; this is the fix that keeps Tab *and* survives a focused
button.)

## 5b. System announcements & attack effects — `scripts/ui/dialogue.gd`, `scripts/core/weapon_fx.gd`

Two small systems, both new — GB has no ambient status display and no attack
VFX at all, so neither has a GB side to compare against.

**`DialogueUI`** (`WindowLayer/Dialogue_UI`, a `TileMap` sibling of
`UI_Menu`, *not* nested inside `UI_Menu`'s toggleable panel) is the "prints
out all system info to the UI" stub turned into its first real use, now with
its own hand-painted panel art (a second `TileSetAtlasSource` using the same
8x8 tileset as `UI_Menu`) and a scene-authored `Control/Label` for the text
rather than one built in code — `@onready var _announce_label: Label =
$Control/Label`, a direct child since the script is attached to
`Dialogue_UI` itself. (An earlier version wrote this as
`$WindowLayer/Dialogue_UI/Control/Label` — a path that only makes sense from
somewhere *above* `Dialogue_UI`, not from a script attached to it; from here
that looks for a child of `Dialogue_UI` literally named "WindowLayer", which
doesn't exist, and fails to resolve.)

`announce()` shows a short-lived status line — the move-range-cap notice
from `## 6`, and now also `scripts/ui/ui_panel.gd`'s Attack/Magic/End turn button
presses (`## 5`, via a direct sibling reference, not routed through
`battle_manager.gd`): uses the inherited `SlidingPanel` slide from the
**bottom** of the screen (same Tween-between-two-positions approach as
`UI_Menu`, but with `_hidden_position` computed *below* `_shown_position`
since this one enters from the opposite edge), holds for `ANNOUNCE_TIME`,
then slides back down — guarded so an older `announce()` call's delayed hide
can't cut off a newer message that overwrote it first.

`_shown_position` isn't just the node's raw scene position — it's computed
by `_compute_shown_position()`. The painted tiles start well down this
TileMap's own local space (`get_used_rect().position.y` is row 13, not row
0 — there's blank canvas above the actual panel art), so naively using the
node's raw position as "shown" left most of the panel below the real
screen's bottom edge even at rest: verified directly, the painted content
spanned screen Y 599–791 against a 648-tall viewport, i.e. only its top
~50px was ever actually visible. `_compute_shown_position()` instead
anchors the painted content's bottom edge just above the real viewport's
bottom edge (`BOTTOM_MARGIN = 8px`), reading `get_viewport().get_visible_rect().size`
at runtime rather than a guessed constant, so it stays correct if the art
is repainted or the window is resized — verified against the project's
real 1152×648 viewport: content now renders at screen Y 448–640, fully
inside `[0, 648]`.

It can also be opened/closed manually now, the same way `UI_Menu` is, but on
its **own key**: `dialogue_toggle` (bound to **D** in `project.godot`'s
`[input]` section), handled in `_input()` +
`get_viewport().set_input_as_handled()`, same reasoning as `## 5`'s Tab fix
even though D isn't a special engine key — consistent defensive pattern
either way. Deliberately a separate key from `menu_toggle`, not the same
one, so the battle panel and this status panel can be shown independently
instead of always sliding together. `_manual_open` tracks whether a
`dialogue_toggle` press is holding the panel open; `announce()`'s own
auto-hide checks this flag first so it can't slide the panel away out from
under someone who explicitly opened it — verified directly: triggering
`announce()` while manually opened leaves the panel open past
`ANNOUNCE_TIME` instead of auto-closing.

Both panels inherit `_match_camera_zoom()` and the painted-height measurement
from `WindowPanel`, and the slide animation/`opened`/`closed` signals from
`SlidingPanel` (which calls `_match_camera_zoom()` in its own `_ready()`), so
those behaviours are defined once rather than copied per panel.

No turn indicator lives here — `ui_panel.gd` had a `_turn_label` briefly, then
this file grew its own equivalent right after that one was removed, and
that got removed too. Turn state is planned to surface through the
MAGIC/ATTACK/END buttons' own state once end-turn is wired to them directly
(`## 5`), not a separate text label.

**`WeaponFx`** (`Weapon`, a `Sprite2D` sibling under the scene root, not
owned by either unit) plays a 2-frame slice of `weapons.png`, positioned
wherever `play_swing(at_position, direction)` is told to appear. It's a
shared prop rather than something each `Unit` owns because it's purely
visual and reused identically for both sides; `BattleActions` and `EnemyAI`
(`## 6`) call it, once per physical attack, at the attacker's
position, passing the attacker's own `facing`. Guards against re-triggering
mid-swing with a simple `_playing` flag; not awaited by its caller, so it
plays concurrently with whatever else that attack is doing rather than
blocking the turn.

`weapons.png`'s 8 frames rotate a sword through 45° steps (a full turn) —
verified visually: frame 0 is straight down, 2 is straight left, 4 is
straight up, 6 is straight right, with a diagonal frame between each
cardinal pair. This used to just play all 8 back-to-back as one
direction-agnostic flourish regardless of which way the attacker was
facing. Now split into 4 non-overlapping 2-frame swings via
`ATTACK_FRAMES`, one per cardinal facing — `{DOWN: [0,1], LEFT: [2,3], UP:
[4,5], RIGHT: [6,7]}` — each pair starting at that direction's own cardinal
frame and arcing into the adjacent diagonal, so the sword actually swings
toward wherever the attacker is facing instead of always doing a full
rotation. `Unit.Dir` (DOWN/LEFT/RIGHT/UP) is now the single shared
direction enum for both `PlayerUnit` and `EnemyUnit`, so either unit's
`facing` passes straight through to `WeaponFx.play_swing()` as `direction`
with no translation needed — verified directly (dir 0/1/2/3 in play back frames [0,1]/[2,3]/
[6,7]/[4,5] respectively, and a real in-range attack with the player facing
RIGHT correctly played frame 6).

## 6. Turn-based battle — `scripts/battle/battle_manager.gd`

This is the one system with **no real GB counterpart** — `main.c`'s handling
of `ui_menu_idx` is a literal `/* TODO */`, so everything here is new,
built per an explicit decision to flesh the battle system out for real rather
than leave it a stub.

`BattleManager` is deliberately an orchestrator rather than the whole battle
system. The individual responsibilities live in separate scripts:
`BattleSetup` (roster discovery and start-cell placement), `BattleActions`
(player movement and attack rules), `EnemyAI` (enemy turn), and
`BattleOutcome` (win/lose presentation and return to title). `BattleManager`
owns only the turn-state machine and the signal wiring between those helpers
and the scene.

- `TurnState` (`PLAYER_TURN → BUSY → ENEMY_TURN → GAME_OVER`) is the turn
  loop GB never built. The player's start cell comes from `start_cell` in
  `resources/player_stats.tres`, which `PlayerUnit._ready()` copies before
  `BattleManager._ready()` lays out the battle; `_ready()` asks `BattleSetup`
  to discover the enemies and resolve their start cells, creates a `FadeOverlay`, builds the `BattleActions`/`EnemyAI`/
  `BattleOutcome` helpers, and wires `grid_map.confirm_pressed` /
  `ui_panel.action_chosen` / `ui_panel.opened` / `ui_panel.closed` to
  handlers. Note there's no `_unhandled_input`/menu-toggle handling here
  anymore — `ui_panel` (`scripts/ui/ui_panel.gd`) owns opening/closing itself (`## 5`),
  this file only reacts to the result.
  - The `Camera2D` (`BattleCamera` in `scripts/Camera/battle_camera.gd`) frames the whole
    battlefield automatically: it derives `position` (painted-board centre)
    and `zoom` (fit the TileMap's actual world-space used rect plus a margin
    into the real viewport) from the grid, and re-fits on viewport resize.
    Reading the used rect and the tile set's real cell size means a
    non-square board, a board not starting at cell (0, 0), or a changed tile
    size still frames the outermost row/column instead of assuming the
    nominal `board_size_px()` bounds. Its `grid` reference and `margin` are
    both authored on the `Camera2D` node in `scenes/main.tscn` rather than looked
    up by a hardcoded
    sibling name or left as runtime-only defaults, and any
    unit placed on the board — the player's or an enemy's start cell —
    stays in frame. It is not follow-based, but it doesn't need to be since
    the entire 10x10 board is always visible.

**Multiple enemies.** `enemies: Array[EnemyUnit]` replaces what used to be a
single `@onready var enemy: EnemyUnit = $Enemy` — populated by
`BattleSetup.collect_enemies()` scanning `get_children()` for anything that
`is EnemyUnit`, rather than bound to one hardcoded node path. This is
specifically what makes
duplicating the `Enemy` node in the editor (`Enemy2`, `Enemy3`, ...) work
without any script change: every `EnemyUnit` sibling under the scene root is
picked up automatically, however many there are.
  - Each enemy's starting cell comes from `start_cell` in its own UnitStats
    `.tres` (`## 4`) rather than a single shared constant — subclasses copy
    it into `grid_pos`, and `Unit._ready()` does
    `position = grid_to_world(grid_pos)` before `BattleManager._ready()`.
    `scenes/main.tscn` points the two current enemies at distinct resources,
    `enemy_stats.tres` (`(7, 7)`) and `enemy2_stats.tres` (`(6, 6)`), so the
    shipped layout is valid without relying on the runtime resolver.
  - One case per-unit stats can't cover on their own: duplicating an `Enemy`
    node in the editor also duplicates its `stats` reference, so a freshly
    duplicated enemy shares its original's `start_cell` until someone points
    it at a different resource.
    `BattleSetup.resolve_start_positions()` guards against this: it builds an
    `occupied` list starting with the player's cell, and for each enemy
    already in that list (or off-grid), reassigns its `grid_pos` via
    `grid_map.find_free_cell()` — a square-ring search outward
    from its current cell for the nearest unoccupied **and walkable** one —
    before appending it and moving to the next. The player is checked the
    same way first, so a random map that happens to place rock or water on a
    unit's authored start cell relocates it instead of spawning it inside an
    obstacle. This is now a safety net for future
    duplicate-and-run copies rather than something the shipped two-enemy
    scene depends on; giving the duplicate a distinct `start_cell` resource
    still always wins over the auto-placement, since the guard only triggers
    on an actual collision.
  - Combat queries live on the pure `Combat` helper (`scripts/battle/combat.gd`):
    `nearest_enemy(from, enemies)` (nearest living enemy by grid distance,
    ties broken by array order), `all_enemies_defeated(enemies)`, and
    `living_enemy_cells(enemies, excluding)` (every living enemy's
    `grid_pos`, optionally leaving one out). Battle code uses these instead
    of re-reading `enemy.grid_pos`/`enemy.is_alive()` ad hoc.
- `_on_panel_opened()`/`_on_panel_closed()` set `grid_map.input_enabled`
  (false/true) and refresh the stats display (`ui_panel.update_stats(player)`
  right as it opens) — this is what stops `TacticsGrid` (`## 3`) from
  accepting clicks/pathing while the menu is up. (An earlier version of this
  recomputed from *two* independently-toggled panels' state, since
  `battle_menu.gd` and `ui_panel.gd` used to be separate systems that could each be
  open; now that they're merged into one, it's back to a direct set.)
- `_on_confirm_pressed()` is the "move" half of a turn and delegates the
  actual move to `BattleActions.move_player()`, which computes a path with
  `TacticsGrid.compute_path_for(player.grid_pos, cell, Combat.living_enemy_cells(enemies), _moves_left)`
  — every living enemy's cell blocks the player's path, not just one — shows
  it, walks it, clears it. Each turn the player has `move_range` tiles
  (`_moves_left`) to split over as many moves as it likes: each move spends
  the tiles walked, announces what is left (`MOVES 2 ATK POWER 80%`), and the
  panel opens by itself once movement runs out. Only one ATTACK or MAGIC
  is allowed per turn, and it ends the turn; "ENEMY TURN" and "YOUR TURN" are
  announced as the turns change so the next turn is clearly a new one. Each
  enemy also attacks at most once in the enemies' turn. Walking weakens the attack
  that follows: `Combat.attack_potency()` takes `move_attack_penalty` percent
  (10) off per tile walked that turn, down to `min_attack_potency` (50), for
  the player's ATTACK/MAGIC and, in `EnemyAI`, for every enemy's and the
  boss's attacks too. `_start_player_turn()` refills the movement when the
  next player turn begins. Attacks
  work the same way with `_has_attacked`: pressing ATTACK or MAGIC again before
  the next player turn shows "ONE ATTACK PER TURN" in the dialogue box. This is the
  Godot-side equivalent of GB's A-button path/highlight/walk sequence in
  `main()`, just gated by `TurnState` instead of running any time. GB places
  no cap on path length at all; this now does — `UnitStats.move_range`
  from the player's `.tres` (new, GB has no movement-range concept to
  port; each unit's resource supplies its own).
  The cap is applied inside `compute_path_for()` rather than by each caller,
  so a path longer than the cap is **truncated** to the first
  `stats.move_range` steps rather than the whole move being rejected, while
  clicking a far cell still moves you as far as allowed instead of doing
  nothing; `dialogue.announce("MOVED FROM %d,%d
  TO %d,%d" % [...])` (`DialogueUI`, `## 5b`) then reports the move — `from`
  is `path[0]` (the path's own start cell, not a separately-tracked
  variable), `to` is `player.grid_pos` read after `walk_path()` finishes, so
  it reflects where the truncated move actually landed. "MOVED FROM..."
  rather than "PLAYER MOVED FROM..." specifically because it was measured
  against `_announce_label`'s actual font/box: the longer phrasing wraps to
  2 lines that only just fit the 17px-tall box (14px needed), while dropping
  the redundant "PLAYER" fits on a single line with real margin (7px
  needed). Earlier versions showed first a static "MAX RANGE REACHED"
  message, then just the destination tile alone, here instead. Once the move
  lands, `ui_panel.open()` (`UIPanel.open()`, `## 5` — a new method mirroring
  its existing `close()`) slides the battle panel open automatically, so
  Attack/Magic/End turn are one click away right after moving instead of
  requiring a separate manual `menu_toggle` press every turn. This reuses
  `_on_panel_opened()`'s existing wiring (`## 5`/above) to disable grid input
  the moment it opens, same as if the player had pressed Tab themselves.
- `_on_action_chosen()` delegates the "act" half to
  `BattleActions.player_attack()` — what GB's `/* TODO */` would have needed
  to become: range checks (`UnitStats.attack_range` / `magic_range`), MP
  cost (`UnitStats.magic_cost`), and damage (`Combat.physical_damage()` —
  `max(1, atk - def)` — for physical, flat `UnitStats.magic_damage` ignoring
  `def` for magic). With
  more than one enemy and
no target-picker UI (a
  deliberately separate feature from just surviving multiple enemies, so out
  of scope here), `BattleActions.player_attack()` auto-targets
  `Combat.nearest_enemy(player.grid_pos, enemies)`
  — the nearest *living* enemy — the same default most SRPGs fall back to
  without an explicit target selection step; `target == null` (every enemy
  already dead, shouldn't happen mid-battle) bails out with no action. Calls
  `ui_panel.close()` only once an action actually succeeds — see `## 5` for
  why that's not the panel's own job to decide unconditionally. A physical
  ATTACK also fires `weapon_fx.play_swing(player.position, player.facing)`
  (fire-and-forget, not awaited) — the attacker's own `facing` (already
  updated by the `face_towards()` call just above) picks which of
  `WeaponFx`'s 4 directional swings plays, see `## 5b`. MAGIC doesn't, since
  `weapons.png` is a sword and there's no spell-effect art yet to trigger
  instead. Once damage is applied, `dialogue.announce("%s HIT FOR %d DMG" %
  [verb, damage])` (or `"%s DEFEATED ENEMY"` if that hit dropped the target
  to 0 HP) reports the effect the same way the move announcement does —
  same one-line budget on `_announce_label`, measured the same way
  (`"ATTACK HIT FOR 99 DMG"` still fits on one line at this font/box size,
  so no realistic damage value can overflow it). A kill also immediately
  `await`s `target.play_defeat()` (`## 4`) right there — flashed/hidden the
  moment *that* enemy dies, not deferred to `_end_battle()`, since with
  multiple enemies a kill needs its own feedback whether or not it was the
  last one standing. `Combat.all_enemies_defeated(enemies)` (not "is the enemy dead") is
  what actually ends the battle.
- `EnemyAI.run_turn()` (called by `_start_enemy_turn()`) is entirely new:
  every living enemy in `enemies` acts once, in array order — not
simultaneously, so two enemies can never
  both path into the same cell at once. Each one paths toward the player if
  not already adjacent (`TacticsGrid.adjacent_cell_near`, picking whichever open
  neighbor of the player's cell is closest to it, skipping cells occupied by
  other living enemies or the player), then attacks if in range,
  same per-enemy logic the single-enemy version used to run once. Its path
  gets the same per-unit `stats.move_range` cap as the player's, and
  blockers are `Combat.living_enemy_cells(enemies, e)` (every *other* living enemy, `e`
  left out of its own blocker list) plus the player's cell appended — so an
  enemy later in the loop already treats an earlier one's *new* position as
  solid, the same way it already treats the player's cell as solid. (`+` on
  a typed `Array[Vector2i]` and an untyped `[x]` literal silently produces
  an untyped array at runtime, which `compute_path_for()`'s typed-array
  parameter then rejects — caught via a real runtime test with 2 enemies;
  fixed by `append()`-ing onto the typed array instead of concatenating.)
  Each enemy's attack triggers the same `weapon_fx.play_swing()` at
  `e.position`, passing `e.facing` (set by its own `face_towards()` call
  just above, same as the player's). The loop also bails early
  (`if not player.is_alive(): break`) so a second/third enemy doesn't keep
  acting against an already-defeated player.
- `BattleOutcome.finish(message, defeated = null)` (called by
  `_end_battle()`) is the sequence that plays once either the player or every
  enemy is dead: if `defeated` is passed (always
  `player`, for the `GAME OVER` case — there's only ever one player unit),
  `await defeated.play_defeat()` (`## 4`) flickers and hides it right on the
  battlefield first. The `GAME WON` case passes nothing, since — per the
  per-kill handling above — whichever enemy died last already got its own
  flash/hide at the moment it happened; there's no single "the enemy" left
  to flash again here. Either way, `await dialogue.announce(message)`
  (`"GAME WON"`/`"GAME OVER"`, `## 5b`) reports the result the same way a
  normal attack does, held for its usual `ANNOUNCE_TIME` and slid away
  again, and only then does `_fade.fade_out()` + `change_scene_to_file` on
  the title scene from `resources/scene_paths.tres`
  return to the title — reusing `FadeOverlay` the way GB's `main()` reuses
  `fadeout()` between the game and the title screen. An earlier version
  fired a full-screen white fade immediately on defeat with a static
  `ui_panel` result label and no per-unit feedback at all; this replaces
  that with the defeated unit's own flash/disappear plus the same Dialogue
  UI used for every other combat report, so the ending reads as "that unit
  lost" before it cuts to "here's the result" and back to title.

## 7. Fades & title screen

- `scripts/ui/fade_overlay.gd`: a full-screen `ColorRect` faded via `Tween` on
  `color:a`. GB's `fadeout()`/`fadein()` (`main.c`) step `BGP_REG` through
  `0xE4 → 0xF9 → 0xFE → 0xFF` — ending on an **all-white** palette — so this
  fades to white, not black, to match. `snap_opaque()`/`snap_transparent()`
  let `battle_manager.gd` start a scene already-white and fade *in*, the way
  GB's `main()` calls `fadeout()` before reloading VRAM and `fadein()` after.
- `scripts/ui/result_screen.gd`: a `CanvasLayer` (layer 50, below
  `FadeOverlay`'s 100) that fades the shared `art/result_screen.png`
  illustration in full-screen for `BattleOutcome.finish()` (`## 6`). Both
  outcomes use the same image; `show_result()` tweens the root's alpha in,
  and a dark-green `ColorRect` behind the image
  blends away any rounding sliver. The whole overlay is built in code
  (`RESULT_IMAGE`/`FADE_TIME` constants) rather than authored in a scene.
- Title-screen selection and pointer are split across two scripts on two
  different nodes, since a single node can only carry one script:
  - `scripts/title/title_screen.gd` (on the scene root) mirrors `titlescreen.c`'s
    `run_titlescreen()` menu loop: a 3-option list (`_buttons`), navigated
    with `cursor_up`/`cursor_down` and confirmed with `confirm` (`InputActions`),
    plus each `Button`'s native `pressed` signal for mouse clicks. Keyboard-selected
    feedback is each `Button`'s built-in focus outline (`grab_focus()`) —
    there's no hand icon tracking the selection anymore (see below).
    - Option index `2` (Multiplayer) intentionally does nothing on confirm,
      matching GB's own `TITLE_MULTIPLAYER` case in `titlescreen.c`, which
      "plays the selection animation but stays on the menu" —
      `src/multiplayer/` has no networking code at all on the GB side, and
      building real multiplayer was explicitly out of scope here too.
    - START and CONTINUE both just fade out and load `scenes/main.tscn` — GB has no
      save/load either (`main.c` has an explicit `Future:` TODO to
      distinguish them once one exists), so this doesn't invent a save
      system GB doesn't have.
  - `scripts/title/title_screen_pointer.gd` (on `$Control/Sprite2D`, a plain
    `Sprite2D`) is
    a mouse-following pointer instead: it repositions itself to the mouse
    every `_process()` frame and swaps `texture` by hand between
    `hand_1.webp`/`hand_2.webp` based on
    `Input.is_mouse_button_pressed(MOUSE_BUTTON_LEFT)`, to show the "clicked"
    look while the left mouse button is held. This is GB's
    `UIPointer`/`pointer_anim_select` (`src/UI/ui_pointer.c`) re-purposed for
    mouse-driven rather than d-pad-driven selection — same two textures, same
    normal-vs-pressed idea, continuous position instead of snapping between
    fixed menu-row coordinates.
    - This node used to be a `TextureButton` (relying on its native
      `texture_normal`/`texture_pressed` swap instead of the manual one
      above), which caused a real bug: a `TextureButton` is a `Control`, and
      `Control`s always participate in Godot's mouse hit-testing regardless
      of `mouse_filter` tuning. Since this pointer always sits exactly on top
      of the mouse (that's its whole job) and renders above the real UI
      buttons in z-order, it was silently intercepting clicks meant for
      whatever button was actually under the cursor — reported as "the
      SpritePointer doesn't trigger the buttons when clicked." A plain
      `Sprite2D` is never a `Control`, so it can't participate in GUI input
      routing or block a click at all — the fix is architectural (change the
      node type), not a `mouse_filter` value. `scenes/pointer.tscn`'s root
      node type changed accordingly, and both scenes that instance it
      (`scenes/main.tscn`, `scenes/title_screen.tscn`) had their now-invalid `Control`-only
      instance overrides (`mouse_filter`, `layout_mode`/`offset_*`) removed —
      `scenes/title_screen.tscn`'s `offset_left`/`offset_top` were converted to an
      equivalent `position` instead of just being dropped, so the pointer's
      starting placement didn't shift.
    - It's now its own reusable scene, `scenes/pointer.tscn`, and is also
      instanced inside `scenes/main.tscn` under `WindowLayer/UI_Menu` — the same
      pointer used for both the title screen and the in-game panel from
      `## 5`. It hides the OS mouse cursor while it's actually visible on
      screen, and shows it again the instant it isn't — driven by
      `visibility_changed`/`is_visible_in_tree()`, not by `_ready()`/
      `_exit_tree()`. That distinction matters here specifically because of
      the reuse: on the title screen this node is visible immediately, but
      in `scenes/main.tscn` its parent `UI_Menu` starts hidden (`ui_panel.gd`) and
      only becomes visible when the panel slides open. Hiding the cursor
      unconditionally in `_ready()` would hide it for the *entire* game
      session — including regular grid gameplay, where this pointer never
      renders to replace it — leaving no visible cursor at all. Gating on
      real visibility keeps its effect scoped to only when it's shown, so it
      doesn't interfere with the grid's own cursor (`tile_map.gd`'s
      mouse-hover highlight) during normal play.
    - `scenes/pointer.tscn`'s root bakes in `scale = Vector2(2, 2)`, tuned for the
      title screen's ancestor scale (`Control`'s `~4.67`, giving a combined
      render scale of `~9.34`). Nested under `UI_Menu` instead, it would
      also inherit that node's `~3.86` scale from `_match_camera_zoom()` (`##
      5`) on top of its own baked-in `2`, combining to `~7.7` — visibly
      oversized next to the panel. `scenes/main.tscn`'s instance of this node
      overrides `scale = Vector2(1, 1)` to correct for its *own* parent
      context (bringing the combined scale back down to `~3.86`, matching
      the rest of `UI_Menu`) without touching the shared scene or the title
      screen's instance, which still uses the baked-in `2`.

## 7b. Multiplayer: custom maps, codes and local 2-player — `scripts/multiplayer/`

The title screen's MULTIPLAYER opens `scenes/multiplayer.tscn`
(`multiplayer_menu.gd`, which builds its UI in code). Everything there works
on one `CustomMap`, kept in the `CustomMatch` autoload so it is still there
after a battle.

| File | Role |
|---|---|
| `custom_map.gd` (`CustomMap`) | The map: `MapTheme` (GRASS/DESERT/DUNGEON), size (4-16 a side), rock per cell, hero, 1-8 monsters, optional chest. `problems()` says what stops it being played (no hero, a unit walled off...). `tile_for(cell)` picks the cell's tile from `THEME_TILES` by a hash of its position, so a map always looks the same. Text format: theme line, then one row per line, `o` ground, `X` rock, `H` hero, `M` monster, `C` chest (letters only, so typeable on WriterUI). |
| `map_code.gd` (`MapCode`) | Passwords: the map packed into bits (header, rocks as a bitmap or Rice-coded gaps, whichever is shorter, units, CRC-6), then 14 bits per 3 letters A-Z. Typical codes are 24-30 letters; `decode()` rejects mistyped codes (`last_error`). |
| `map_generator.gd` (`MapGenerator`) | Random maps: rock clumps, hero on the left, 2-4 monsters on the right, chest in the middle; retries until `problems()` is empty, then fills unreachable ground with rock. |
| `map_library.gd` (`MapLibrary`) | Saves maps as `user://maps/NAME.txt`; lists those plus the built-in `res://Map/Custom/*.txt` (exported through `include_filter`). |
| `custom_match.gd` (autoload `CustomMatch`) | The map and mode (`two_player`) for the battle; `active` from PLAY until the battle ends. START on the title screen clears it. |
| `monster_controller.gd` (`MonsterController`) | Player 2's turn: each monster in turn shows its reachable cells; tap one (or the monster to stay), then ATTACK or END TURN in the battle panel when the hero is in reach. |
| `multiplayer_menu.gd` | The screen: board preview (a real `TacticsGrid`), tools ROCK/HERO/MONSTER/CHEST, NEW MAP, THEME, SHOW CODE (also copies it), ENTER CODE and SAVE (WriterUI keyboard), LOAD, VS CPU, 2 PLAYER, BACK. |

In the battle, `BattleManager._build_custom_battle()` paints the map with
`TacticsGrid.load_custom_map()`, places the hero and chest, and makes one copy
of the scene's Enemy/Enemy2 per monster. There is no story narration; the
monsters' turn is `MonsterController` (2 PLAYER) or `EnemyAI` (VS CPU); the
battle ends with P1 WINS / P2 WINS (or YOU WIN / GAME OVER) and goes back to
the Multiplayer screen. WriterUI's `display_group`/`display_tail` show a long
code in groups of 3, only its end, so it fits the name box.

## 8. Where Godot deliberately differs from GB

| Decision | GB build | Godot build | Why |
|---|---|---|---|
| Grid size | 15x15 | 10x10 | Kept the size the Godot project already had rather than matching GB. |
| Input | d-pad only | mouse *and* keyboard | Mouse support already existed in the pre-existing `tile_map.gd`; kept it and added keyboard alongside. |
| Battle menu | Stub (`/* TODO */`, no combat resolves) | Full turn-based system: HP/ATK/DEF/MP, enemy AI, win/lose | Explicitly requested — GB's own build never finished this. |
| Enemy | Declared, never implemented | Real unit with AI | Same reason. |
| Multiplayer | Menu option present, plays an animation, does nothing | Same — menu option present, does nothing | Explicitly deprioritized; GB has no networking to port from either. |
| Save/Continue | Not implemented (explicit GB TODO) | Not implemented — CONTINUE behaves like START | Nothing to port; not invented on the Godot side either. |
| Level art (`levels/level1.c`) | Included in `main.c` but never drawn — dead code | Not ported | Confirmed unused in the actual GB `main()` before starting. |

## 9. Tuning reference

| Want to change... | Edit |
|---|---|
| Grid size | `GRID_SIZE` in `scripts/core/tile_map.gd` |
| Cursor/path/grass tile art | `TILE_GRASS`/`TILE_CURSOR`/`TILE_PATH` in `scripts/core/tile_map.gd` — remember to also register any new atlas coordinate as `N:0/0 = 0` under `scenes/main.tscn`'s `TileSetAtlasSource` |
| Player/enemy stats, attack/magic range, magic cost/damage | `resources/player_stats.tres` / `resources/enemy_stats.tres` / `resources/enemy2_stats.tres` — edit the `.tres` directly, no code change needed |
| Movement speed | `STEP_TIME` in `scripts/core/unit.gd` |
| Player starting position | `start_cell` in `resources/player_stats.tres` — any in-grid cell is kept in frame by the `Camera2D` below |
| Enemy starting position(s) | `start_cell` in each enemy's UnitStats `.tres` (`enemy_stats.tres`, `enemy2_stats.tres`) — add more enemies by duplicating the `Enemy` node with its own stats resource; they're discovered automatically (`## 6`) |
| Camera framing | `Camera2D` in `scenes/main.tscn` — `grid` (which TileMap to frame) and `margin` are scene-authored (the script has no duplicate default); `position`/`zoom` are derived from the TileMap's painted used rect, its real cell size and the viewport |
| Project window / stretch | `[display]` in `project.godot` — 1152×648 base viewport, `canvas_items` stretch mode and `keep` aspect |
| Movement range per turn | `move_range` in each unit's stats `.tres` |
| Return-to-title scene / start-battle scene | `title_scene` / `battle_scene` in `resources/scene_paths.tres` |
| Board cell size | `CELL_PX` in `scripts/core/tile_map.gd` — `_ready()` applies it to the board's `TileSet` |
| Cursor/confirm key bindings | `cursor_left/right/up/down` and `confirm` in `project.godot`'s `[input]` section (names in `scripts/core/input_actions.gd`) |
| Menu-toggle key binding (default: Tab) | `menu_toggle` in `project.godot`'s `[input]` section |
| Dialogue panel toggle key binding (default: D) | `dialogue_toggle` in `project.godot`'s `[input]` section |
| Battle panel stat label positions | `VBoxContainer2` in `scenes/main.tscn` (scene-authored — no code to edit) |
| Win/lose messages | `"GAME WON"`/`"GAME OVER"` strings passed to `BattleOutcome.finish()` in `scripts/battle/battle_outcome.gd` |
| Result illustration duration | `RESULT_SCREEN_TIME` in `scripts/battle/battle_outcome.gd` |
| Defeat flash speed/count | `DEFEAT_FLASH_COUNT`/`DEFEAT_FLASH_TIME` in `scripts/core/unit.gd` |
| System-announcement layout/timing | `scripts/ui/dialogue.gd` (`_announce_label` position, `ANNOUNCE_TIME`) |
| Dialogue panel's on-screen height/gap when shown | `BOTTOM_MARGIN` in `scripts/ui/dialogue.gd` |
| Weapon-swing speed/frames | `ATTACK_FRAMES`/`FRAME_TIME` in `scripts/core/weapon_fx.gd` |
| Fade colour, button flash/rest colours, result backdrop | `resources/ui_palette.tres` |
| Fade speed | `duration` arguments in `scripts/ui/fade_overlay.gd` |
| Mouse-pointer centering on the title screen | `pointer_offset` export on `scripts/title/title_screen_pointer.gd` (editable directly in the Inspector, no code change needed) |

## 10. Known rough edges

- Battle panel and title-screen hand-pointer positions are reasonable
  estimates (computed from layout, not pixel-checked in the editor) — nudge
  the constants above if anything looks off. Stat label positions are
  scene-authored now (`VBoxContainer2`), so this no longer applies to them;
  the win/lose result no longer has its own on-screen position at all, since
  it now goes through the Dialogue UI's existing label instead of a
  separately-positioned one (`## 5`/`## 6`).
- `scripts/title/title_screen_pointer.gd`'s `pointer_offset` default (`-24, -24`) is a
  guess at centering the hand texture under the mouse based on the button's
  rect size in `scenes/title_screen.tscn`, not a pixel-verified value.
- `EnemyUnit`'s 4-frame direction order is assumed to match `PlayerUnit`'s
  convention (down/left/right/up) — not independently verified against
  `Enemy1.png`.
- No terrain variety yet — `is_walkable()` in `scripts/core/tile_map.gd` and the
  `TileType`
  switch in GB's `main.c` are both single-case today; both were written with
  the hook in place for when that changes.
- No target-picker UI for ATTACK/MAGIC with multiple enemies — always
  auto-targets the nearest living one (`## 6`). Fine for the current demo;
  would need real work (click-to-select a specific enemy sprite) if the
  player should ever be able to choose.
- Enemy AI doesn't plan a flanking route around a blocked chokepoint —
  verified directly with 2 enemies approaching the player from the same side.
  `TacticsGrid.adjacent_cell_near()` now accepts the occupied cells and skips
  them, so the second enemy won't target the cell its ally is standing on, but
  the chosen neighbour is still picked by Manhattan distance and the path is
  capped by `move_range`; a long detour can therefore leave an enemy one turn
  short of attacking. It closes the gap on the following turn.
- Camera framing is no longer a fixed view (see `## 6`): `BattleCamera`
  derives it from the TileMap's actual painted bounds and the viewport, so
  the whole grid — including its outermost row/column — and any unit on it
  stays visible without follow logic. Units placed outside the grid are the
  only thing it won't show.
