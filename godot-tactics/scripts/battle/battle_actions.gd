class_name BattleActions
extends RefCounted

## Player-turn actions: movement and ATTACK/MAGIC resolution. Each method owns
## the rules for one action and reports whether it actually happened, so
## BattleManager can stay focused on turn state and scene transitions.

var _player: PlayerUnit
var _enemies: Array[EnemyUnit]
var _grid: TacticsGrid
var _ui_panel: UIPanel
var _dialogue: DialogueUI
var _weapon_fx: WeaponFx
var _magic_fx: MagicFx


func _init(
	player: PlayerUnit,
	enemies: Array[EnemyUnit],
	grid: TacticsGrid,
	ui_panel: UIPanel,
	dialogue: DialogueUI,
	weapon_fx: WeaponFx,
	magic_fx: MagicFx
) -> void:
	_player = player
	_enemies = enemies
	_grid = grid
	_ui_panel = ui_panel
	_dialogue = dialogue
	_weapon_fx = weapon_fx
	_magic_fx = magic_fx


## Walks the player toward `cell`, at most `max_steps` tiles (what is left
## of its movement this turn). Returns the tiles walked: 0 when the click is
## already on the player's cell or has no usable path, which leaves the turn
## in the player's hands.
func move_player(cell: Vector2i, max_steps: int) -> int:
	var path: Array[Vector2i] = _grid.compute_path_for(
		_player.grid_pos, cell, Combat.living_enemy_cells(_enemies), max_steps
	)
	if path.size() < 2:
		return 0

	# A longer path is capped rather than rejected, so a committed click still
	# moves the unit toward its destination. If the cap stopped it short of
	# `cell`, tell the player where it actually landed.
	var truncated := path[path.size() - 1] != cell

	_grid.show_path(path)
	await _player.walk_path(path)
	_grid.clear_path()

	if truncated:
		var from := path[0]
		var to := _player.grid_pos
		# "MOVED FROM ... TO ..." rather than "PLAYER MOVED FROM ... TO ..."
		# so the line fits the announcement box without wrapping.
		_dialogue.announce("MOVED FROM %d,%d TO %d,%d" % [from.x, from.y, to.x, to.y])
	return path.size() - 1


## Resolves ATTACK or MAGIC against the nearest living enemy, dealing
## `potency` percent of the full damage (less after walking this turn; see
## Combat.attack_potency()). Returns false without changing the turn when
## there is no target, the target is out of range, or the player cannot
## afford a spell. Validation, state changes and feedback are separate
## helpers so a change to one cannot disturb the others.
func player_attack(is_magic: bool, potency: int = 100) -> bool:
	var target := Combat.nearest_enemy(_player.grid_pos, _enemies)
	if target == null:
		return false
	if not _can_attack(target, is_magic):
		return false

	var damage := _resolve_attack(target, is_magic, potency)
	await _play_attack_feedback(target, is_magic, damage)
	return true


## MP/range gate. Announces why the action cannot happen and leaves the turn
## with the player; never mutates battle state.
func _can_attack(target: EnemyUnit, is_magic: bool) -> bool:
	if is_magic and _player.mp < _player.stats.magic_cost:
		_dialogue.announce("NOT ENOUGH MP")
		return false
	if Combat.distance(_player.grid_pos, target.grid_pos) > _attack_range(is_magic):
		_dialogue.announce("OUT OF RANGE")
		return false
	return true


func _attack_range(is_magic: bool) -> int:
	return _player.stats.magic_range if is_magic else _player.stats.attack_range


## Applies the state-changing part of the action: facing, weapon effect, MP
## cost and damage (scaled to `potency` percent). Returns the damage dealt so
## feedback can report it without recomputing the combat rules.
func _resolve_attack(target: EnemyUnit, is_magic: bool, potency: int) -> int:
	_player.face_towards(target.grid_pos)
	# ATTACK swings the sword at the player; MAGIC bursts on the target.
	if is_magic:
		_magic_fx.play_at(target.position)
	else:
		_weapon_fx.play_swing(_player.position, _player.facing)

	var damage: int = Combat.scaled_damage(
		_player.stats.magic_damage
		if is_magic
		else Combat.physical_damage(_player.atk, target.def),
		potency
	)
	if is_magic:
		_player.mp -= _player.stats.magic_cost
	target.take_damage(damage)
	return damage


## Plays the attack animation and reports the result, including the target's
## own defeat feedback when this hit was the killing blow.
func _play_attack_feedback(target: EnemyUnit, is_magic: bool, damage: int) -> void:
	await _player.play_attack()
	_ui_panel.update_stats(_player)
	_ui_panel.close()

	var verb := "MAGIC" if is_magic else "ATTACK"
	if target.is_alive():
		_dialogue.announce("%s HIT FOR %d DMG" % [verb, damage])
		return
	_dialogue.announce("%s DEFEATED ENEMY" % verb)
	# Flashed/hidden here, at the moment this specific enemy dies, rather
	# than deferred to the end-of-battle sequence — with more than one
	# enemy, killing one mid-battle needs its own feedback whether or not
	# it was the last one standing.
	await target.play_defeat()
