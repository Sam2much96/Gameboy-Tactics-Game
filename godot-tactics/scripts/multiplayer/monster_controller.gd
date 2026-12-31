class_name MonsterController
extends RefCounted

## Player 2's turn in a local two-player custom battle (CustomMatch.two_player):
## the second player moves and attacks with each living monster by hand, in
## place of EnemyAI. Same rules as the AI's monsters: walk up to the
## monster's move_range, then one attack on the hero if it is within
## attack_range, weaker after walking (Combat.attack_potency()).
##
## For each monster, in turn:
##   1. The camera and cursor go to it, and the cells it can reach light up.
##      Tap (or confirm) one of them to walk there, or the monster itself to
##      stay. Opening the battle panel (Tab, a double-tap) also stays.
##   2. If the hero is now in reach, the battle panel opens with the
##      monster's stats: ATTACK hits the hero, END TURN (or closing the
##      panel) lets the monster wait. Otherwise play moves to the next one.

## Pause after each monster's attack, so the damage line can be read.
const ACTION_PAUSE := 0.6

var _enemies: Array[EnemyUnit]
var _player: PlayerUnit
var _grid: TacticsGrid
var _ui_panel: UIPanel
var _dialogue: DialogueUI
var _weapon_fx: WeaponFx
var _camera: BattleCamera

## The monster Player 2 is moving now (null outside Player 2's turn), so the
## battle panel can show its stats rather than the hero's.
var active_unit: EnemyUnit = null


func _init(
	enemies: Array[EnemyUnit],
	player: PlayerUnit,
	grid: TacticsGrid,
	ui_panel: UIPanel,
	dialogue: DialogueUI,
	weapon_fx: WeaponFx,
	camera: BattleCamera
) -> void:
	_enemies = enemies
	_player = player
	_grid = grid
	_ui_panel = ui_panel
	_dialogue = dialogue
	_weapon_fx = weapon_fx
	_camera = camera


func run_turn() -> void:
	var living: Array[EnemyUnit] = []
	for enemy in _enemies:
		if enemy.is_alive():
			living.append(enemy)
	for i in living.size():
		if not _player.is_alive():
			break
		active_unit = living[i]
		await _control(living[i], i + 1, living.size())
	active_unit = null
	_grid.clear_path()


func _control(enemy: EnemyUnit, number: int, total: int) -> void:
	_camera.focus_on(enemy.position)
	_grid.place_cursor(enemy.grid_pos)
	_dialogue.announce("P2 MONSTER %d OF %d" % [number, total])

	var blockers := Combat.living_enemy_cells(_enemies, enemy)
	blockers.append(_player.grid_pos)
	var reach := _reachable(enemy.grid_pos, enemy.stats.move_range, blockers)
	var walked := 0
	while true:
		# Light up where it can go (show_path() draws every cell after the
		# first, so the monster's own cell leads the list).
		var shown: Array[Vector2i] = [enemy.grid_pos]
		shown.append_array(reach)
		_grid.show_path(shown)
		var picked: Variant = await _next_cell_or_panel()
		if picked == null or picked == enemy.grid_pos:
			break
		if not picked in reach:
			_dialogue.announce("TOO FAR")
			continue
		var path := _grid.compute_path_for(enemy.grid_pos, picked, blockers, enemy.stats.move_range)
		if path.size() < 2:
			continue
		_grid.show_path(path)
		await enemy.move_along(path)
		walked = path.size() - 1
		break
	_grid.clear_path()

	if Combat.distance(enemy.grid_pos, _player.grid_pos) > enemy.stats.attack_range:
		if _ui_panel.is_open:
			_ui_panel.close()
		return
	if not _ui_panel.is_open:
		_ui_panel.open()
	_ui_panel.update_stats(enemy)
	while true:
		var action := await _next_action()
		if action == MenuCommands.MAGIC:
			_dialogue.announce("MONSTERS HAVE NO MAGIC")
			continue
		if action == MenuCommands.ATTACK:
			await _attack(enemy, walked)
		break
	if _ui_panel.is_open:
		_ui_panel.close()


func _attack(enemy: EnemyUnit, walked: int) -> void:
	enemy.face_towards(_player.grid_pos)
	_weapon_fx.play_swing(enemy.position, enemy.facing)
	var potency := Combat.attack_potency(
		walked, enemy.stats.move_attack_penalty, enemy.stats.min_attack_potency
	)
	var damage := Combat.scaled_damage(Combat.physical_damage(enemy.atk, _player.def), potency)
	_player.take_damage(damage)
	_dialogue.announce("MONSTER HIT FOR %d DMG" % damage)
	await enemy.get_tree().create_timer(ACTION_PAUSE).timeout


## Cells `from` can walk to within `steps` tiles (not counting `from`),
## going around rock and `blockers`.
func _reachable(from: Vector2i, steps: int, blockers: Array[Vector2i]) -> Array[Vector2i]:
	var cells: Array[Vector2i] = []
	var distance := {from: 0}
	var queue: Array[Vector2i] = [from]
	while not queue.is_empty():
		var cell: Vector2i = queue.pop_front()
		if distance[cell] >= steps:
			continue
		for step in [Vector2i.LEFT, Vector2i.RIGHT, Vector2i.UP, Vector2i.DOWN]:
			var next: Vector2i = cell + step
			if distance.has(next) or not _grid.is_walkable(next) or next in blockers:
				continue
			distance[next] = distance[cell] + 1
			cells.append(next)
			queue.append(next)
	return cells


## The next cell Player 2 taps or confirms on the board, or null if the
## battle panel opens first.
func _next_cell_or_panel() -> Variant:
	var wait := _Wait.new()
	var on_panel := wait.finish.bind(null)
	_grid.confirm_pressed.connect(wait.finish)
	_ui_panel.opened.connect(on_panel)
	await wait.done
	_grid.confirm_pressed.disconnect(wait.finish)
	_ui_panel.opened.disconnect(on_panel)
	return wait.result


## The battle panel command Player 2 picks, or END_TURN if the panel is
## closed without one.
func _next_action() -> String:
	var wait := _Wait.new()
	var on_closed := wait.finish.bind(MenuCommands.END_TURN)
	_ui_panel.action_chosen.connect(wait.finish)
	_ui_panel.closed.connect(on_closed)
	await wait.done
	_ui_panel.action_chosen.disconnect(wait.finish)
	_ui_panel.closed.disconnect(on_closed)
	return wait.result


## Waits for whichever of several signals comes first.
class _Wait:
	signal done
	var result: Variant = null
	var _finished := false

	func finish(value: Variant = null) -> void:
		if _finished:
			return
		_finished = true
		result = value
		done.emit()
