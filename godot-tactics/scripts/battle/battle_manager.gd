class_name BattleManager
extends Node2D

## Turn-based battle orchestrator. Owns the turn state machine and wires the
## battle scene's signals. The individual rules live in separate scripts:
## BattleSetup (initial roster/placement), BattleActions (player movement and
## attacks), EnemyAI (enemy turn) and BattleOutcome (end-of-battle sequence).
## This keeps the manager focused on "whose turn is it, and what happens next"
## rather than packing every combat detail into one file.

enum TurnState { PLAYER_TURN, BUSY, ENEMY_TURN, GAME_OVER }

## Scene transition targets, authored in resources/scene_paths.tres rather
## than as path literals in code.
@export var scene_paths: ScenePaths = preload("res://resources/scene_paths.tres")

@onready var grid_map: TacticsGrid = $TileMap
@onready var player: PlayerUnit = $Player
@onready var weapon_fx: WeaponFx = $Weapon
@onready var magic_fx: MagicFx = $MagicFx
@onready var ui_panel: UIPanel = $WindowLayer/UI_Menu
@onready var dialogue: DialogueUI = $WindowLayer/Dialogue_UI
@onready var camera: BattleCamera = $Camera2D
@onready var camera_shake: CameraShake = $Camera2D/CameraShake
@onready var chest: TreasureChest = $Chest

## The narration box that tells each map's part of the story
## (Dialogue/Dialog.ink) when its battle begins.
const NARRATION_SCENE := preload("res://UI/NarrationUI.tscn")

## Name of the Marker2D a map can place to put the treasure chest on one of
## its cells; without one the chest keeps its spot in scenes/main.tscn.
const CHEST_MARKER := &"ChestSpot"

## Any number of EnemyUnit siblings under the scene root — not a single
## hardcoded $Enemy — discovered in _ready() rather than @onready-bound to
## one path. This is what lets the scene just be duplicated (Enemy2,
## Enemy3, ...) instead of needing a script change per enemy added.
var enemies: Array[EnemyUnit] = []

var _fade: FadeOverlay
var _actions: BattleActions
var _enemy_ai: EnemyAI
var _outcome: BattleOutcome
## Player 2's hand control of the monsters, in a two-player custom battle
## (CustomMatch.two_player); null otherwise, when EnemyAI runs them.
var _monster_controller: MonsterController
var state: TurnState = TurnState.PLAYER_TURN

## Tiles the player can still walk this turn. Each turn starts with
## stats.move_range, and every move spends the tiles it walked, so the
## movement can be split over several clicks until it runs out.
var _moves_left: int = 0

## Tiles walked so far this turn. Each one weakens this turn's ATTACK/MAGIC
## (Combat.attack_potency()).
var _steps_moved: int = 0

## Set as soon as the player's ATTACK or MAGIC starts, and cleared when the
## next player turn begins. Pressing ATTACK or MAGIC again before then (during
## the attack itself or the enemy turn that follows) shows ATTACK_AGAIN_WARNING
## instead of doing nothing, so the player can see the one-attack rule.
var _has_attacked: bool = false

## What the chest said during the player's current walk ("" if the walk
## never crossed it), announced once the walk ends.
var _chest_message := ""

## Shown in the dialogue box when the player tries a second attack in a turn.
const ATTACK_AGAIN_WARNING := "ONE ATTACK PER TURN"

## Shown when each side's turn begins, so the player can tell one turn from
## the next: a player turn allows one ATTACK or MAGIC, and the enemies' turn
## after it is short.
const ENEMY_TURN_TEXT := "ENEMY TURN"
const PLAYER_TURN_TEXT := "YOUR TURN"

func _ready() -> void:
	# A Multiplayer custom map replaces the story's next map (and its
	# narration); otherwise the battle is the story's current map.
	var map: PackedScene = null
	if CustomMatch.active:
		_build_custom_battle(CustomMatch.map)
	else:
		map = LevelProgress.current_map()
	if map != null:
		grid_map.load_map(map)
		if grid_map.map_markers.has(CHEST_MARKER):
			chest.position = TacticsGrid.grid_to_world(grid_map.map_markers[CHEST_MARKER])
		if not grid_map.map_enemies.is_empty():
			_use_map_enemies()
	enemies = BattleSetup.collect_enemies(self)
	BattleSetup.resolve_start_positions(player, enemies, grid_map)
	_start_player_turn()

	# The camera is zoomed in, so it follows the cursor (wired in BattleCamera)
	# and whichever unit is walking, and starts on the player.
	player.stepped.connect(camera.focus_on_cell)
	player.stepped.connect(_on_player_stepped)
	for enemy in enemies:
		enemy.stepped.connect(camera.focus_on_cell)
	grid_map.place_cursor(player.grid_pos)
	camera.focus_on(player.position, true)
	# Every spell burst (the player's MAGIC, the boss's dark bolts) shakes the view.
	magic_fx.burst_started.connect(camera_shake.shake)

	_fade = FadeOverlay.new()
	add_child(_fade)
	_fade.snap_opaque()

	_actions = BattleActions.new(player, enemies, grid_map, ui_panel, dialogue, weapon_fx, magic_fx)
	_enemy_ai = EnemyAI.new(enemies, player, grid_map, weapon_fx, magic_fx, dialogue)
	_outcome = BattleOutcome.new(
		self, dialogue, _fade, scene_paths.title_scene, scene_paths.battle_scene
	)
	if CustomMatch.active and CustomMatch.two_player:
		_monster_controller = MonsterController.new(
			enemies, player, grid_map, ui_panel, dialogue, weapon_fx, camera
		)

	grid_map.confirm_pressed.connect(_on_confirm_pressed)
	ui_panel.action_chosen.connect(_on_action_chosen)
	ui_panel.opened.connect(_on_panel_opened)
	ui_panel.closed.connect(_on_panel_closed)

	await _fade.fade_in()
	if map != null:
		await _play_narration(Story.knot_for_map(map.resource_path))
	elif CustomMatch.active:
		# No story here: just say who moves first.
		dialogue.announce("P1 TURN" if CustomMatch.two_player else PLAYER_TURN_TEXT)

## Shows `knot` of the story in the narration box, with the battle paused
## (no grid input, no actions) until it has been read. Does nothing for "".
func _play_narration(knot: String) -> void:
	if knot.is_empty():
		return
	var previous_state := state
	state = TurnState.BUSY
	grid_map.input_enabled = false
	var narration := NARRATION_SCENE.instantiate()
	add_child(narration)
	await narration.get_node("Node2D").play_knot(knot)
	narration.queue_free()
	grid_map.input_enabled = true
	state = previous_state

## Builds a Multiplayer CustomMap's battle: paints its board, puts the hero
## and the chest (hidden when the map has none) on their cells, and swaps the
## scene's default enemies for one monster per start cell. The monsters are
## copies of the scene's Enemy and Enemy2, taken in turn, so their looks
## alternate.
func _build_custom_battle(custom: CustomMap) -> void:
	grid_map.load_custom_map(custom)
	player.grid_pos = custom.hero
	player.position = TacticsGrid.grid_to_world(custom.hero)
	if custom.has_chest():
		chest.position = TacticsGrid.grid_to_world(custom.chest)
	else:
		chest.visible = false
		chest.position = TacticsGrid.grid_to_world(-Vector2i.ONE * 100)

	var templates := BattleSetup.collect_enemies(self)
	for template in templates:
		remove_child(template)
	for i in custom.monsters.size():
		var monster := templates[i % templates.size()].duplicate() as EnemyUnit
		add_child(monster)
		# Drawn under the magic burst, like the default enemies.
		move_child(monster, magic_fx.get_index())
		monster.grid_pos = custom.monsters[i]
		monster.position = TacticsGrid.grid_to_world(monster.grid_pos)
	for template in templates:
		template.queue_free()

## A map that brings its own enemies (EnemyUnit children of the map scene,
## such as the boss in Map/Dungeon_Map.tscn) fights only those: the battle
## scene's default Enemy/Enemy2 are removed, and each map enemy is added in
## their place, on the cell it was drawn on in the map.
func _use_map_enemies() -> void:
	for child in get_children():
		if child is EnemyUnit:
			remove_child(child)
			child.queue_free()
	for enemy in grid_map.map_enemies:
		add_child(enemy)
		# Drawn under the magic burst, like the default enemies.
		move_child(enemy, magic_fx.get_index())
		enemy.grid_pos = grid_map.map_enemies[enemy]
		enemy.position = TacticsGrid.grid_to_world(enemy.grid_pos)

## ui_panel (UIPanel, ui_panel.gd) owns its own open/close input handling — see
## its class doc — so this only reacts to the result: suppress grid input
## for as long as it's open or animating, and refresh its stats display
## with current data right as it opens.
func _on_panel_opened() -> void:
	# On Player 2's turn the panel shows the monster being moved.
	if _monster_controller != null and _monster_controller.active_unit != null:
		ui_panel.update_stats(_monster_controller.active_unit)
	else:
		ui_panel.update_stats(player)
	grid_map.input_enabled = false

func _on_panel_closed() -> void:
	grid_map.input_enabled = true

func _on_confirm_pressed(cell: Vector2i) -> void:
	if state != TurnState.PLAYER_TURN:
		return
	# Tapping (or confirming on) the player's own cell opens the battle panel,
	# or closes it again: the touch-screen way to do what Tab does.
	if cell == player.grid_pos:
		if ui_panel.is_open:
			ui_panel.close()
		else:
			ui_panel.open()
		return
	if ui_panel.is_open or _moves_left <= 0:
		return

	state = TurnState.BUSY
	_chest_message = ""
	var steps := await _actions.move_player(cell, _moves_left)
	state = TurnState.PLAYER_TURN
	if steps == 0:
		return
	if not _chest_message.is_empty():
		ui_panel.update_stats(player)

	_moves_left -= steps
	_steps_moved += steps
	if _moves_left > 0:
		# More movement is left: keep the grid clickable, and say how much is
		# left and what walking has cost the attack. The panel can still be
		# opened (Tab or a double-click) to attack from here.
		# The chest's line wins over the moves line: announce() isn't queued,
		# so showing both would hide the first at once.
		if _chest_message.is_empty():
			dialogue.announce("MOVES %d ATK POWER %d%%" % [_moves_left, _attack_potency()])
		else:
			dialogue.announce(_chest_message)
		return
	# Movement used up: open the battle panel right away so Attack/Magic/End
	# turn are one click away.
	if not _chest_message.is_empty():
		dialogue.announce(_chest_message)
	ui_panel.open()

## Walking onto or across the chest's cell tries to open it (see TreasureChest).
func _on_player_stepped(cell: Vector2i) -> void:
	if cell == chest.cell():
		var message := chest.try_open(player)
		if not message.is_empty():
			_chest_message = message

## Percent of full damage the player's ATTACK/MAGIC deals after the tiles it
## has walked this turn.
func _attack_potency() -> int:
	return Combat.attack_potency(
		_steps_moved, player.stats.move_attack_penalty, player.stats.min_attack_potency
	)

func _on_action_chosen(action: String) -> void:
	# On Player 2's turn the panel's commands belong to MonsterController.
	if state == TurnState.ENEMY_TURN:
		return
	var is_attack := action == MenuCommands.ATTACK or action == MenuCommands.MAGIC
	if is_attack and _has_attacked and state != TurnState.GAME_OVER:
		dialogue.announce(ATTACK_AGAIN_WARNING)
		return
	if state != TurnState.PLAYER_TURN:
		return
	match action:
		MenuCommands.ATTACK:
			await _handle_player_attack(false)
		MenuCommands.MAGIC:
			await _handle_player_attack(true)
		MenuCommands.END_TURN:
			ui_panel.close()
			_start_enemy_turn()

## Runs one player attack action and advances the turn only if it succeeded.
## A failed attempt (out of range, not enough MP) leaves the panel open so the
## player can pick something else.
func _handle_player_attack(is_magic: bool) -> void:
	state = TurnState.BUSY
	_has_attacked = true
	var acted := await _actions.player_attack(is_magic, _attack_potency())
	if not acted:
		_has_attacked = false
		state = TurnState.PLAYER_TURN
		return

	if Combat.all_enemies_defeated(enemies):
		if CustomMatch.active:
			await _end_custom_battle("P1 WINS" if CustomMatch.two_player else "YOU WIN")
			return
		# Each map won moves the run on to the next one; only winning the
		# last map wins the game.
		var cleared := LevelProgress.map_index + 1
		if LevelProgress.advance():
			state = TurnState.GAME_OVER
			await _outcome.next_map("MAP %d OF %d CLEAR" % [cleared, LevelProgress.map_count()])
		else:
			state = TurnState.GAME_OVER
			await _play_narration(Story.GAME_WON_KNOT)
			await _end_battle("GAME WON")
		return
	_start_enemy_turn()

func _start_enemy_turn() -> void:
	state = TurnState.ENEMY_TURN
	if _monster_controller != null:
		dialogue.announce("P2 TURN")
		await _monster_controller.run_turn()
	else:
		dialogue.announce(ENEMY_TURN_TEXT)
		await _enemy_ai.run_turn()
	if not player.is_alive() and CustomMatch.active:
		state = TurnState.GAME_OVER
		await player.play_defeat()
		await _end_custom_battle("P2 WINS" if CustomMatch.two_player else "GAME OVER")
		return
	if not player.is_alive():
		# The defeat flashes play first, so the narration reads over the
		# empty spot where the player fell; then the usual GAME OVER.
		state = TurnState.GAME_OVER
		await player.play_defeat()
		await _play_narration(Story.GAME_OVER_KNOT)
		await _end_battle("GAME OVER")
		return
	_has_attacked = false
	_start_player_turn()
	state = TurnState.PLAYER_TURN
	if _monster_controller != null:
		# Hand the board back to Player 1, on the hero.
		grid_map.place_cursor(player.grid_pos)
		camera.focus_on(player.position)
		dialogue.announce("P1 TURN")
	else:
		dialogue.announce(PLAYER_TURN_TEXT)

## A new player turn: the full movement again, and full attack power.
func _start_player_turn() -> void:
	_moves_left = player.stats.move_range
	_steps_moved = 0

## Ends a Multiplayer custom battle with `message` (who won), then goes back
## to the Multiplayer screen, which still shows the same map for a rematch.
func _end_custom_battle(message: String) -> void:
	state = TurnState.GAME_OVER
	CustomMatch.finish()
	await _outcome.finish(message, null, scene_paths.multiplayer_scene)

## Delegates the presentation/transition sequence to BattleOutcome; this
## manager only owns the terminal turn state.
func _end_battle(message: String, defeated: Unit = null) -> void:
	state = TurnState.GAME_OVER
	await _outcome.finish(message, defeated)
