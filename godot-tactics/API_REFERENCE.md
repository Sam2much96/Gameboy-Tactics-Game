# Godot Tactics — API Reference (for porting)

`CODEBASE.md` explains *why* each system exists and how it maps back to the
GBDK/C build. This document is the companion to it: a flat, class-by-class
listing of every field and function in `scripts/**/*.gd`, so a port to
another engine/language can be done method-by-method without re-reading the
narrative. Read `CODEBASE.md` first for context; use this as the checklist.

Signatures use GDScript's own types. `void` methods that `await` something
internally are marked **(async)** — a port needs the equivalent of a
coroutine/promise there, not a plain synchronous call.

## 1. Class hierarchy

```
Node2D
└─ BattleManager                  scripts/battle/battle_manager.gd

CanvasLayer
├─ FadeOverlay                    scripts/ui/fade_overlay.gd
└─ ResultScreen                   scripts/ui/result_screen.gd

RefCounted
├─ InputActions                   scripts/core/input_actions.gd
├─ MenuCommands                   scripts/core/menu_commands.gd
├─ Combat                         scripts/battle/combat.gd
├─ BattleSetup                    scripts/battle/battle_setup.gd
├─ BattleActions                  scripts/battle/battle_actions.gd
├─ EnemyAI                        scripts/battle/enemy_ai.gd
└─ BattleOutcome                  scripts/battle/battle_outcome.gd

Resource
├─ UnitStats                      scripts/core/unit_stats.gd
├─ BossPhase                      scripts/core/boss_phase.gd
├─ BossAttack                     scripts/core/boss_attack.gd
├─ UIPalette                      scripts/core/ui_palette.gd
└─ ScenePaths                     scripts/core/scene_paths.gd

Sprite2D
├─ Unit                           scripts/core/unit.gd
│  ├─ PlayerUnit                  scripts/core/player_unit.gd
│  └─ EnemyUnit                   scripts/core/enemy_unit.gd
│     └─ BossUnit                 scripts/core/boss_unit.gd
├─ WeaponFx                       scripts/core/weapon_fx.gd
└─ (scripts/title/title_screen_pointer.gd — no class_name)

TileMap
├─ TacticsGrid                    scripts/core/tile_map.gd
└─ WindowPanel                    scripts/ui/window_panel.gd
   └─ SlidingPanel                scripts/ui/sliding_panel.gd
      ├─ UIPanel                  scripts/ui/ui_panel.gd
      └─ DialogueUI               scripts/ui/dialogue.gd

Control
└─ (scripts/title/title_screen.gd — no class_name)

Camera2D
└─ BattleCamera                   scripts/Camera/battle_camera.gd
```

Composition (not inheritance): `BattleManager` owns/references one
`TacticsGrid`, one `PlayerUnit`, N `EnemyUnit`, one `WeaponFx`, one
`UIPanel`, one `DialogueUI`, one `FadeOverlay`, plus `BattleSetup`,
`BattleActions`, `EnemyAI` and `BattleOutcome` helpers. Nothing else holds a
reference back to `BattleManager` — every other class only emits signals or
exposes public methods, so `BattleManager` is the single orchestrator. This
is the shape to preserve when porting: one "turn controller" object driving
several independent, unaware-of-each-other subsystems.

---

## 2. `UnitStats` — data only

Plain data resource, no methods. Backs `resources/player_stats.tres`,
`resources/enemy_stats.tres` and `resources/enemy2_stats.tres`.

| Field | Type | Default |
|---|---|---|
| `max_hp` | int | 10 |
| `atk` | int | 5 |
| `def` | int | 2 |
| `max_mp` | int | 0 |
| `move_range` | int | 4 |
| `move_attack_penalty` | int | 10 (percent of damage lost per tile walked earlier that turn) |
| `min_attack_potency` | int | 50 (least percent of damage kept) |
| `attack_range` | int | 1 |
| `magic_range` | int | 2 |
| `magic_cost` | int | 3 |
| `magic_damage` | int | 8 |
| `start_cell` | Vector2i | `(0, 0)` |

Port as a plain struct/dict loaded from whatever data format the target uses
(JSON, YAML, a const table) — no behavior to carry over.

---

## 2d. `UIPalette` — data only

Plain data resource backing `resources/ui_palette.tres`; holds the colours
used by code-built UI instead of literals in scripts.

| Field | Type | Default |
|---|---|---|
| `fade_color` | Color | white |
| `click_flash_color` | Color | `(1, 1, 0.4, 1)` |
| `button_rest_color` | Color | white |
| `result_backdrop_color` | Color | dark green `(0.22, 0.41, 0.31)` |

---

## 2e. `ScenePaths` — data only

Plain data resource backing `resources/scene_paths.tres`; transition targets
are data rather than path literals.

| Field | Type | Default |
|---|---|---|
| `title_scene` | String | `res://scenes/title_screen.tscn` |
| `battle_scene` | String | `res://scenes/main.tscn` |
| `settings_scene` | String | `res://scenes/settings.tscn` |

---

## 2a. `InputActions` — shared input-action names

Constant-only helper naming every custom action declared in `project.godot`'s
`[input]` section: `CURSOR_UP/DOWN/LEFT/RIGHT`, `CONFIRM`, `MENU_TOGGLE` and
`DIALOGUE_TOGGLE`. Scripts reference these instead of string literals, so
rebinding a control only touches the project settings.

---

## 2b. `MenuCommands` — shared menu names

Constant-only helper. `ATTACK`, `MAGIC`, `END_TURN` and `ACTIONS` are the
command ids emitted by `UIPanel.action_chosen` and matched by `BattleManager`.

---

## 2c. `Combat` — pure battle helpers

Static helpers with no node/scene references, shared by `BattleActions`,
`EnemyAI`, `BattleSetup` and `TacticsGrid`.

| Method | Params | Returns | Description |
|---|---|---|---|
| `distance(a, b)` | `Vector2i, Vector2i` | `int` | Manhattan distance between two grid cells. |
| `physical_damage(attack, defence)` | `int, int` | `int` | Damage from a basic physical hit (`max(1, attack - defence)`); shared by the player's ATTACK and enemy retaliation. |
| `attack_potency(steps_moved, penalty, min_potency)` | `int, int, int` | `int` | Percent of full damage kept after walking `steps_moved` tiles this turn: `max(min_potency, 100 - steps_moved * penalty)`. Used for the player, enemies and the boss. |
| `scaled_damage(damage, potency)` | `int, int` | `int` | `damage` at `potency` percent, rounded, never below 1. |
| `nearest_enemy(from, enemies)` | `Vector2i, Array[EnemyUnit]` | `EnemyUnit?` | Nearest living enemy by Manhattan distance, ties broken by array order; `null` if none alive. |
| `living_enemy_cells(enemies, excluding=null)` | `Array[EnemyUnit], EnemyUnit?` | `Array[Vector2i]` | Every living enemy's `grid_pos`, optionally leaving one out (used when that one is the enemy currently pathing). |
| `all_enemies_defeated(enemies)` | `Array[EnemyUnit]` | `bool` | True iff every enemy in the array is dead. |

---

## 3. `Unit` (base class)

Shared grid-bound character state for both sides.

**Fields:** `faction: Faction{PLAYER,ENEMY}`, `Dir{DOWN,LEFT,RIGHT,UP}`,
`max_hp/atk/def/max_mp: int`, `hp/mp: int`, `grid_pos: Vector2i`
(copied from `UnitStats.start_cell` by each subclass), `facing: Dir`. `STEP_TIME = 0.2`,
`DEFEAT_FLASH_COUNT = 5`, `DEFEAT_FLASH_TIME = 0.08`.

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Sets `hp = max_hp`, `mp = max_mp`, snaps world position to `grid_pos`, applies the facing frame. Runs before any parent's `_ready()` (Godot: children ready first) — a port must guarantee the same ordering if start position depends on it. |
| `grid_to_world(cell)` | `Vector2i` | `Vector2` | Cell → pixel centre; delegates to `TacticsGrid.grid_to_world()` so the conversion lives in one place. |
| `is_alive()` | — | `bool` | `hp > 0`. |
| `take_damage(amount)` | `int` | void | `hp = max(hp - amount, 0)`. No death event/signal — callers check `is_alive()` themselves afterward. |
| `move_along(path)` **(async)** | `Array[Vector2i]` (path[0] = current cell) | void | Shared per-step tween loop: updates `facing`/`grid_pos`, calls `_apply_frame()` each step. No-op if `path.size() < 2`. |
| `face_towards(target)` | `Vector2i` | void | Sets `facing` toward `target` (whichever axis has the larger delta wins), reapplies frame. |
| `_direction_from_delta(delta)` | `Vector2i` | `Dir` | Cardinal direction from a step/target delta. |
| `_apply_frame()` | — | void | Virtual frame update; base implementation uses `frame = facing`. |
| `play_defeat()` **(async)** | — | void | Flickers visibility off/on `DEFEAT_FLASH_COUNT` times (`DEFEAT_FLASH_TIME` each), ends hidden. Shared by both subclasses so it lives here. |

---

## 4. `PlayerUnit extends Unit`

**Fields:** `stats: UnitStats` (`@export`, preloaded from
`player_stats.tres`). `DIR_FRAME` maps `Dir → sprite frame index` (0-3).
Inherits `facing: Dir` and `STEP_TIME` from `Unit`.

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Sets `faction = PLAYER`, copies `max_hp/atk/def/max_mp` and `start_cell` from `stats`, calls `super._ready()` (which snaps to that cell and applies the starting frame). |
| `_apply_frame()` | — | void | `frame = DIR_FRAME[facing]`. |
| `walk_path(path)` **(async)** | `Array[Vector2i]` (path[0] = current cell) | void | Awaits the inherited `move_along()`. No-op if `path.size() < 2`. |
| `play_attack()` **(async)** | — | void | Purely cosmetic 0.3s hold — does not deal damage itself. |

---

## 5. `EnemyUnit extends Unit`

**Fields:** `stats: UnitStats` (`enemy_stats.tres` by default;
`enemy2_stats.tres` on the second enemy in `scenes/main.tscn`). Inherits `facing`,
`STEP_TIME`, `move_along()`, and `face_towards()` from `Unit`. Like
`PlayerUnit`, it only ever shows a facing frame — no idle/walk/attack split.

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Same stat/start-cell copy pattern as `PlayerUnit._ready()`, sets `faction = ENEMY`, calls `super._ready()`. |

**Porting note:** movement/facing/direction logic now lives once on `Unit`
and is inherited by both subclasses; only the frame rendering differs
(`PlayerUnit._apply_frame()` maps through `DIR_FRAME`, `EnemyUnit` uses the
base `frame = facing`).

---

## 6. `TacticsGrid extends TileMap`

Grid rendering, cursor input, and pathfinding — the one system with no
dependency on turn/combat state.

**Fields:** `GRID_SIZE = 10`, `CELL_PX = 16` (applied to the board `TileSet`
in `_ready()`), layer ids `BASE_LAYER = 0` / `OVERLAY_LAYER = 1`, tile atlas
coords for the overlay (`TILE_GRASS`, `TILE_CURSOR`, `TILE_PATH`),
`CURSOR_REPEAT_DELAY = 0.16`, `input_enabled: bool`,
`cursor_cell: Vector2i`, `path_cells: Array[Vector2i]`, internal
`_astar: AStarGrid2D`, `_repeat_timer: float`.

**Signals:** `confirm_pressed(cell)`, `cursor_moved(cell)`.

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Aligns the board TileSet's cell size with `CELL_PX`, fills `BASE_LAYER` with the grass tile, configures the `AStarGrid2D` (4-directional, no diagonals), draws initial overlay. |
| `is_within_grid(cell)` | `Vector2i` | `bool` | Bounds check against `GRID_SIZE`. |
| `is_walkable(cell)` | `Vector2i` | `bool` | In-bounds. Terrain-solidity is the hook for future water/wall tiles. |
| `grid_to_world(cell)` | `Vector2i` | `Vector2` | **Static.** Single source of the cell → pixel-centre formula (`cell * CELL_PX + CELL_PX/2`), shared with `Unit.grid_to_world()`. |
| `board_size_px()` | — | `Vector2` | **Static.** Full board extent in pixels, `Vector2(GRID_SIZE, GRID_SIZE) * CELL_PX`; used by `BattleCamera` for framing. |
| `cell_size_px()` | — | `Vector2` | Reads the board TileSet's actual tile size (falling back to `CELL_PX` before one is assigned), so camera framing never assumes a duplicate constant. |
| `compute_path_for(from, to, blockers, max_steps=-1)` | `Vector2i, Vector2i, Array[Vector2i], int` | `Array[Vector2i]` | 4-directional A*. `blockers` are marked solid temporarily, the path is found (empty if `to` is itself blocked), then the same blockers are un-marked. `max_steps` caps the path to that many moves from `from`; `-1` means uncapped. Returns `[]` if `from`/`to` are out of bounds. |
| `adjacent_cell_near(target, from, blocked=[])` | `Vector2i, Vector2i, Array[Vector2i]` | `Vector2i` | Picks whichever walkable cell orthogonally adjacent to `target` is closest to `from`, skipping cells in `blocked`; returns `from` if none are usable. |
| `find_free_cell(near, occupied)` | `Vector2i, Array[Vector2i]` | `Vector2i` | Square-ring search outward from `near` for the nearest walkable cell not in `occupied`. Used in `BattleSetup.resolve_start_positions()` for units whose authored start cell is blocked or shared. |
| `show_path(path)` | `Array[Vector2i]` | void | Stores `path_cells`, redraws overlay. |
| `clear_path()` | — | void | Clears `path_cells`, redraws overlay. |
| `_unhandled_input(event)` | `InputEvent` | void | Mouse-move → moves cursor; left-click → moves cursor *and* emits `confirm_pressed`. Skipped entirely if `input_enabled == false`. |
| `_input(event)` | `InputEvent` | void | Handles the `confirm` action (`InputActions.CONFIRM`) and consumes it, emitting `confirm_pressed` at the current cursor. Skipped if `input_enabled == false`. |
| `_process(delta)` | `float` | void | Polls `cursor_left/right/up/down` every frame; first press moves immediately, held press repeats every `CURSOR_REPEAT_DELAY`. Skipped if `input_enabled == false`. |
| `_try_move_cursor(dir)` | `Vector2i` | void | Moves cursor by `dir` if the target cell is in-bounds. |
| `_set_cursor(cell)` | `Vector2i` | void | Updates `cursor_cell`, emits `cursor_moved`, redraws overlay. No-op if unchanged. |
| `_redraw_overlay()` | — | void | Clears `OVERLAY_LAYER` tiles, redraws `path_cells` + cursor. |

**Porting note:** `compute_path_for` is the only pathfinding entry point
used by `BattleActions`/`EnemyAI` — a port just needs *a* 4-directional A*
with temporary-solid support and the optional start-relative step cap behind
this same signature; Godot's `AStarGrid2D` itself doesn't need to survive the
port.

---

## 7. `UIPanel extends SlidingPanel` (the battle action menu)

Slide-in/off-screen MAGIC/ATTACK/END panel + HP/ATK/DEF/MP display. The two
WindowLayer panels share a small base chain: `WindowPanel`
(`scripts/ui/window_panel.gd`) handles the CanvasLayer/camera-zoom mismatch and
painted-height measurement; `SlidingPanel` (`scripts/ui/sliding_panel.gd`) adds
the slide animation and `opened`/`closed` signals. `UIPanel` only owns the
action buttons, stats labels and the `menu_toggle` key.

| Shared base member | Description |
|---|---|
| `WindowPanel.FALLBACK_ZOOM` | Scale used when no `Camera2D` is active. |
| `WindowPanel._match_camera_zoom()` | Matches the world camera's zoom (compensates for `CanvasLayer` ignoring zoom). |
| `WindowPanel._painted_height(fallback_px)` | Measures the painted tile height, falling back to a supplied value. |
| `SlidingPanel.SLIDE_TIME` | Shared slide duration (`0.35s`). |
| `SlidingPanel.opened` / `closed` | Emitted when the slide-in starts / slide-out finishes. |
| `SlidingPanel.open()` / `close()` | Public, caller-driven open/close; never toggles on its own. |
| `SlidingPanel._slide_in()` / `_slide_out()` | Animate between the computed shown/hidden positions. |
| `SlidingPanel._on_slide_in_finished()` | Hook for subclasses after the slide-in completes. |

**Fields:** `ACTIONS := MenuCommands.ACTIONS` (`["attack", "magic", "end"]`),
`palette: UIPalette` (`@export`, preloaded from `ui_palette.tres`),
`FALLBACK_PANEL_HEIGHT_PX`, `CLICK_FLASH_TIME`,
`_buttons: Array[Button]` (3, scene-bound), label refs for HP/ATK/DEF/MP.

**Signals:** `action_chosen(action: String)`; `opened`/`closed` are inherited
from `SlidingPanel`.

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Calls `SlidingPanel._ready()` (zoom match, slide positions, initial hidden state), then wires each button's `pressed` to `_on_option_pressed`. |
| `_fallback_panel_height()` | — | `float` | Supplies this panel's fallback height to `SlidingPanel._panel_height()`. |
| `_on_slide_in_finished()` | — | void | Grabs focus on the first button once the panel has arrived. |
| `update_stats(player)` | `Unit` | void | Refreshes the HP/ATK/DEF/MP labels. |
| `_on_option_pressed(index)` | `int` | void | Ignored unless the panel is fully open (not hidden or sliding). Announces the button's own text, flashes it, and emits `action_chosen(ACTIONS[index])`. |
| `_input(event)` | `InputEvent` | void | Handles `InputActions.MENU_TOGGLE` (Tab), consuming the event so focus-cycling does not also see it. A left mouse double-click shows the panel when it is closed (consumed so the grid does not take it as a cell click); it never hides it. |
| `_is_double_click(event)` | `InputEvent` | `bool` | True for a left-button `InputEventMouseButton` press with `double_click` set. |

**Porting note:** `opened`/`closed`/`action_chosen` are the entire contract
`BattleManager` depends on — a port's equivalent widget needs those three
events plus `open()`/`close()`/`update_stats()`; the tile-painted rendering
and Tab/focus quirk are Godot-specific and do not need to survive.

---

## 8. `DialogueUI extends SlidingPanel` (status/announcement bar)

Bottom-sliding panel for short status messages. Sliding, `opened`/`closed`
and the `open()`/`close()` API come from `SlidingPanel`; this class only
computes the bottom-anchored shown position and owns the announcement text.

**Fields:** `ANNOUNCE_TIME`, `BOTTOM_MARGIN`, `FALLBACK_PANEL_HEIGHT_PX`,
`FALLBACK_TILE_PX`, `_manual_open: bool`.

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Sets `_slide_from_bottom = true` before calling `SlidingPanel._ready()`. |
| `_fallback_panel_height()` | — | `float` | Supplies this panel's fallback height. |
| `_compute_shown_position()` | — | `Vector2` | Anchors the painted content's bottom edge just above the viewport's bottom edge. |
| `announce(text)` **(async)** | `String` | void | Shows/keeps the panel open, sets the text, waits `ANNOUNCE_TIME`, then auto-hides unless manually pinned. |
| `_input(event)` | `InputEvent` | void | Handles `dialogue_toggle` (D), toggling `_manual_open` and sliding accordingly. |

**Porting note:** only `announce(text)` is called from outside this file
(by `BattleActions`, `BattleOutcome` and `UIPanel`) — that's the whole surface a port needs to
replicate; the manual-toggle/slide mechanics can be reimplemented however
fits the target UI framework.

---

## 9. `WeaponFx extends Sprite2D` (attack swing effect)

**Fields:** `ATTACK_FRAMES: {Unit.Dir: [int,int]}` (2-frame swing per
cardinal direction), `FRAME_TIME = 0.14`, `_playing: bool`.

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Starts hidden, frame 0. |
| `play_swing(at_position, direction)` **(async)** | `Vector2, Unit.Dir` | void | No-op if already playing. Positions itself, shows, steps through the 2 frames for `direction`, then hides. Not awaited by its caller (`BattleActions`/`EnemyAI`) — plays concurrently rather than blocking the turn. |

`Unit.Dir` (`DOWN,LEFT,RIGHT,UP` = `0,1,2,3`) is the single shared direction
enum, so any unit's `facing` passes straight through as `direction` with no
translation. **A port must preserve this ordinal mapping** or translate
explicitly at the call site.

---

## 10. `FadeOverlay extends CanvasLayer` (screen transitions)

**Fields:** `palette: UIPalette` (`@export`, preloaded from
`ui_palette.tres`); `fade_color` supplies the overlay colour.

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Builds a full-screen transparent `ColorRect` (palette `fade_color`) on layer 100. |
| `snap_opaque()` | — | void | Sets alpha to 1 instantly (no tween). |
| `snap_transparent()` | — | void | Sets alpha to 0 instantly. |
| `fade_out(duration=0.4)` **(async)** | `float` | void | Tweens alpha 0→1. |
| `fade_in(duration=0.4)` **(async)** | `float` | void | Tweens alpha 1→0. |

The shipped palette fades to **white**, not black — intentional, matches the
GB build's palette-fade endpoint (see `CODEBASE.md ## 7`). Keep this if the
port cares about that visual parity; otherwise it's an arbitrary color
choice.

---

## 10a. `ResultScreen extends CanvasLayer` (end-of-battle illustration)

Full-screen result picture shown by `BattleOutcome.finish()` before the
return to the title screen. Built entirely in code, with its backdrop colour
coming from the shared palette resource.

**Fields:** `RESULT_IMAGE` (`preload` of `art/result_screen.png`),
`palette: UIPalette` (`@export`, preloaded from `ui_palette.tres`),
`FADE_TIME = 0.3`, private `_root: Control`.

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Sets layer 50 and builds the transparent root, palette-coloured backdrop and full-screen `TextureRect` (nearest filtering, aspect-covered). |
| `show_result()` **(async)** | — | void | Tweens the root's alpha from 0 to 1 over `FADE_TIME`. |

Note the layer: 50 keeps it below `FadeOverlay` (100), so the white fade can
cover it on the way out.

---

## 11. `BattleManager extends Node2D` — turn-state orchestrator

`BattleManager` owns the turn-state machine and the scene signal wiring. The
individual rules live in the RefCounted helpers below, so this class only
decides whose turn it is and what happens next. See `CODEBASE.md ## 6` for
the narrative.

**Fields:** `TurnState{PLAYER_TURN, BUSY, ENEMY_TURN, GAME_OVER}`,
`scene_paths: ScenePaths` (`@export`, preloaded from
`scene_paths.tres`), references to `grid_map`, `player`, `weapon_fx`, `ui_panel`, `dialogue`,
`enemies: Array[EnemyUnit]`, `_fade: FadeOverlay`, `_actions: BattleActions`,
`_enemy_ai: EnemyAI`, `_outcome: BattleOutcome`, `state: TurnState`,
`_moves_left: int` (tiles the player can still walk this turn; starts at `stats.move_range`), `_steps_moved: int` (tiles walked this turn, which weaken this turn's ATTACK/MAGIC), `_has_attacked: bool` (true from the moment the player's ATTACK/MAGIC starts until the next player turn).

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` **(async)** | — | void | Uses `BattleSetup` to discover enemies and resolve start cells; creates and snaps `FadeOverlay` opaque; builds `BattleActions`, `EnemyAI` and `BattleOutcome`; wires `grid_map`/`ui_panel` signals; fades in. |
| `_on_panel_opened()` | — | void | Refreshes stat display, disables grid input. |
| `_on_panel_closed()` | — | void | Re-enables grid input. |
| `_on_confirm_pressed(cell)` **(async)** | `Vector2i` | void | **Move step.** Ignored outside `PLAYER_TURN`, while the panel is open, or once `_moves_left` is 0. Delegates to `BattleActions.move_player(cell, _moves_left)` and spends the tiles walked. With movement left it announces e.g. `MOVES 2 ATK POWER 80%` and leaves the grid clickable; once movement runs out it opens `ui_panel`. |
| `_attack_potency()` | — | `int` | `Combat.attack_potency()` for `_steps_moved` and the player's stats. |
| `_start_player_turn()` | — | void | Gives the player its full `move_range` again and clears `_steps_moved`. Called in `_ready()` and after each enemy turn. |
| `_on_action_chosen(action)` **(async)** | `String` | void | If ATTACK/MAGIC is pressed while `_has_attacked` is set, announces `ATTACK_AGAIN_WARNING` ("ONE ATTACK PER TURN") and does nothing else. Otherwise dispatches `UIPanel.action_chosen` against `MenuCommands.ATTACK` / `MAGIC` / `END_TURN` → `_handle_player_attack(false)` / `_handle_player_attack(true)` / (close panel + `_start_enemy_turn()`). |
| `_handle_player_attack(is_magic)` **(async)** | `bool` | void | Sets `BUSY`, delegates to `BattleActions.player_attack(is_magic, _attack_potency())`, restores `PLAYER_TURN` on failure, ends the battle on victory, or starts the enemy turn. |
| `_start_enemy_turn()` **(async)** | — | void | Sets `ENEMY_TURN`, delegates to `EnemyAI.run_turn()`, ends the battle on player death, announces `ENEMY_TURN_TEXT` ("ENEMY TURN") first; otherwise clears `_has_attacked`, calls `_start_player_turn()`, returns to `PLAYER_TURN` and announces `PLAYER_TURN_TEXT` ("YOUR TURN"). |
| `_end_battle(message, defeated=null)` **(async)** | `String, Unit?` | void | Sets `GAME_OVER` and delegates presentation/transition to `BattleOutcome.finish()`. |

### 11a. `BattleSetup extends RefCounted`

Scene-level battle setup, kept separate from the turn loop.

| Method | Params | Returns | Description |
|---|---|---|---|
| `collect_enemies(root)` | `Node` | `Array[EnemyUnit]` | **Static.** Collects every direct `EnemyUnit` child under `root`, in scene order. |
| `resolve_start_positions(player, enemies, grid)` | `Unit, Array[EnemyUnit], TacticsGrid` | void | **Static.** Ensures the player and each enemy start on a unique, walkable cell, moving blocked/duplicate/off-grid units to the nearest free cell. The shipped scene already gives each unit a distinct `start_cell` in its stats `.tres`; this is the safety net for blocked terrain and future duplicated enemies. |

### 11b. `BattleActions extends RefCounted`

Player movement and ATTACK/MAGIC resolution, including their dialogue/UI
feedback. Constructed with the battle's `PlayerUnit`, enemies, grid, UI panel,
`DialogueUI` and `WeaponFx`.

**Fields:** none — ranges, MP cost and magic damage come from the player's
`UnitStats` resource (`attack_range`, `magic_range`, `magic_cost`,
`magic_damage`, `move_range`).

| Method | Params | Returns | Description |
|---|---|---|---|
| `move_player(cell, max_steps)` **(async)** | `Vector2i, int` | `int` | Computes a path with living enemies as blockers and capped at `max_steps` (the movement left this turn), walks it, announces a truncated move, and returns the tiles walked (0 when it did not move). |
| `player_attack(is_magic, potency = 100)` **(async)** | `bool, int` | `bool` | Auto-targets the nearest living enemy and deals `potency` percent of the full damage (`Combat.scaled_damage()`). Validates MP/range and announces failures without changing the turn. On success: faces target, plays the physical swing effect, applies damage, plays the attack animation, refreshes stats, closes the panel, announces the hit/kill, and plays the target's defeat animation. |

### 11c. `EnemyAI extends RefCounted`

Enemy-turn behavior. Constructed with the enemies, player, grid,
`WeaponFx`, `MagicFx` and the `DialogueUI` (for boss announcements).

**Fields:** `ENEMY_TURN_DELAY`, `BOSS_PAUSE` (seconds after a boss stage change or attack).

| Method | Params | Returns | Description |
|---|---|---|---|
| `run_turn()` **(async)** | — | void | Waits `ENEMY_TURN_DELAY`, then each living enemy paths adjacent to the player (blocked by other enemies + the player, capped at that enemy's `stats.move_range`) and attacks within its `stats.attack_range`, its damage scaled by `_potency()` for the tiles it just walked. A `BossUnit` plays `_boss_turn()` instead. Stops early if the player dies. |
| `_walk_toward_player(enemy, steps)` **(async)** | `EnemyUnit, int` | `int` | Walks up to `steps` cells toward a free cell next to the player; returns the tiles walked. |
| `_potency(enemy, walked)` | `EnemyUnit, int` | `int` | `Combat.attack_potency()` for the enemy's stats, the same rule as the player's. |
| `_boss_turn(boss)` **(async)** | `BossUnit` | void | `update_phase()`; on a new stage announces its title and flashes the boss. Counts down attack rests, then uses `choose_attack()` for the current distance; with none, walks `move_range()` toward the player and tries again. |
| `_boss_attack(boss, attack, potency)` **(async)** | `BossUnit, BossAttack, int` | void | Faces the player, plays the swing or magic burst, deals `attack.damage()` scaled to `potency` (less after walking), heals the boss by `drain` of it, starts the attack's rest, and announces e.g. `DARK BOLT 1 DMG` / `DRAIN 2 DMG +1 HP`. |

### 11c-2. `BossUnit extends EnemyUnit`, `BossPhase`, `BossAttack extends Resource`

`BossUnit` (scripts/core/boss_unit.gd) animates the two frame sets of its sheet
and fights in stages. **Exports:** `phases: Array[BossPhase]`. **Fields:**
`phase_index`.

| Method | Returns | Description |
|---|---|---|
| `current_phase()` | `BossPhase` | The current stage (null with no phases). |
| `move_range()` | `int` | `stats.move_range` + the stage's `move_bonus`. |
| `update_phase()` | `bool` | Moves to the latest stage whose `hp_percent` the HP has reached and applies its ATK/DEF bonuses; true when the stage changed. |
| `tick_cooldowns()` | void | Counts down each attack's rest; once per boss turn. |
| `choose_attack(distance)` | `BossAttack` | First attack of the stage in range and not resting, or null. |
| `used_attack(attack)` | void | Starts the attack's rest (`cooldown` turns). |
| `heal(amount)` | void | Adds HP, capped at `max_hp`. |
| `play_phase_change()` **(async)** | void | Flickers the sprite, ending visible. |

`BossPhase` exports `hp_percent`, `title`, `atk_bonus`, `def_bonus`,
`move_bonus`, `anim_frame_time` and `attacks: Array[BossAttack]` (best first).
`BossAttack` exports `title`, `min_range`, `max_range`, `power`, `pierce`,
`drain`, `cooldown` and `effect` (`SWING` or `BURST`); `in_range(distance)`
and `damage(boss_atk, defence)` (= `max(1, boss_atk + power − defence)`,
without the defence when `pierce`).

### 11d. `BattleOutcome extends RefCounted`

End-of-battle presentation and scene transition. Constructed with the host
node, dialogue panel, fade overlay and title-scene path.

**Fields:** `RESULT_SCREEN_TIME`.

| Method | Params | Returns | Description |
|---|---|---|---|
| `finish(message, defeated=null)` **(async)** | `String, Unit?` | void | Plays the defeated unit's animation, announces the result, shows the full-screen result illustration for `RESULT_SCREEN_TIME`, fades out, and changes to the title scene. |

Combat queries live on `Combat` (`distance`, `nearest_enemy`,
`living_enemy_cells`, `all_enemies_defeated`), and grid searches live on
`TacticsGrid` (`adjacent_cell_near`, `find_free_cell`).

### Turn state machine

```
PLAYER_TURN --(move)--> BUSY --(move finishes)--> PLAYER_TURN
PLAYER_TURN --(attack/magic succeeds)--> BUSY --> PLAYER_TURN (or GAME_OVER on win)
PLAYER_TURN --(end turn)--> ENEMY_TURN --> PLAYER_TURN (or GAME_OVER on loss)
any --> GAME_OVER (terminal)
```

`BUSY` exists purely to gate grid/menu input while an animation-driving
`await` is in flight; a port using real async/await or a coroutine
scheduler could fold `BUSY` into "an action is in progress" rather than a
distinct enum value, as long as input stays gated for the same window.

---

## 12. Title-screen scripts (menu only, not part of battle)

Not part of the turn-based system, listed for completeness since they're in
the same project.

### `scripts/title/title_screen.gd extends Control` (no `class_name`)

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Wires each of 3 buttons' `pressed` to `_on_option_chosen`, focuses the first. |
| `_input(event)` | `InputEvent` | void | `cursor_up/down` move focus between the 3 options and `confirm` confirms the focused one; these events are consumed before the Button's native `ui_*` navigation can also react. |
| `_on_option_chosen(i)` **(async)** | `int` | void | Option 2 (Multiplayer) does nothing (matches GB). Options 0/1 (Start/Continue) fade out and change to `scene_paths.battle_scene` (`resources/scene_paths.tres`, `res://scenes/main.tscn`) — identical behavior for both, no save system exists. |

### `scripts/title/title_screen_pointer.gd extends Sprite2D` (no `class_name`)

| Method | Params | Returns | Description |
|---|---|---|---|
| `_ready()` | — | void | Sets idle texture, connects `visibility_changed` to update OS mouse-cursor visibility. |
| `_exit_tree()` | — | void | Restores the OS mouse cursor. |
| `_process(delta)` | `float` | void | Skipped if not visible. Follows the mouse (+ `pointer_offset`), swaps texture between idle/clicked based on left-mouse-button state. |
| `_update_mouse_mode()` | — | void | Hides the OS cursor while this node is visible in the tree, shows it otherwise. |

---

## 13. Godot-specific mechanisms to replace when porting

These are the engine features load-bearing enough to need a direct
equivalent in the target — everything else above is plain logic/data:

| Mechanism | Used by | Replace with |
|---|---|---|
| `await`/coroutine functions (`Tween.finished`, `Timer.timeout`) | almost every animated method (`walk_path`, `play_swing`, `announce`, `_slide_in/out`, `_end_battle`, ...) | The target's async/await, promises, or a coroutine/sequencer system — timing behavior (steps finish before the next line runs) is depended on throughout |
| `Tween` (`create_tween().tween_property(...)`) | movement steps, panel slides, fade, button flash | Any interpolation/animation system driving position, color, or alpha over time |
| Signals (`confirm_pressed`, `cursor_moved`, `opened`, `closed`, `action_chosen`) | `TacticsGrid`, `UIPanel` → `BattleManager` | An event/observer/callback system — `BattleManager` never polls, it only reacts |
| `AStarGrid2D` | `TacticsGrid.compute_path_for` | Any 4-directional A* with temporary-solid-cell support |
| `@export` fields (`stats`, `palette`, `scene_paths`, `pointer_offset`, `margin`, `grid`) | `PlayerUnit`, `EnemyUnit`, `UIPanel`, `FadeOverlay`, `ResultScreen`, `BattleManager`, `scripts/title/title_screen.gd`, `BattleCamera`, `scripts/title/title_screen_pointer.gd` | Externally-authored/serialized instance data (`.tres` resources, level/scene editor fields, or a config file per instance) |
| `@onready` scene-tree lookups (`$Path/To/Node`) | most `_ready()` methods | Explicit references injected/wired at construction time |
| `CanvasLayer` ignoring `Camera2D` zoom (`WindowPanel._match_camera_zoom()` workaround) | `UIPanel`, `DialogueUI` (shared via `WindowPanel`/`SlidingPanel`) | Only relevant if the target has the same "UI layer ignores world camera zoom" behavior — otherwise this workaround has nothing to port |
| `get_tree().change_scene_to_file(...)` | `BattleOutcome.finish`, `title_screen._on_option_chosen` | Whatever scene/state transition mechanism the target uses |
| Project input actions (`menu_toggle` = Tab, `dialogue_toggle` = D, `cursor_*` = arrows, `confirm` = Enter/Space) | `project.godot` `[input]`, names mirrored by `InputActions` | Static input bindings in the target's own config — no runtime registration |
