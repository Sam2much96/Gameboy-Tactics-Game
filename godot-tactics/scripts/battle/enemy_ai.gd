class_name EnemyAI
extends RefCounted

## Enemy-turn behavior: each living enemy paths toward the player and attacks
## when adjacent. Kept separate from BattleManager so the turn loop only has
## to decide whose turn it is.

## Pause after the player's turn ends, so the enemy phase reads as a distinct
## beat rather than starting on the same frame as the last player action.
const ENEMY_TURN_DELAY := 0.3

var _enemies: Array[EnemyUnit]
var _player: PlayerUnit
var _grid: TacticsGrid
var _weapon_fx: WeaponFx


func _init(
	enemies: Array[EnemyUnit], player: PlayerUnit, grid: TacticsGrid, weapon_fx: WeaponFx
) -> void:
	_enemies = enemies
	_player = player
	_grid = grid
	_weapon_fx = weapon_fx


## Each living enemy acts once, in array order (the order they were discovered
## under the scene root). Blockers are recomputed per enemy so earlier enemies
## already occupy their new cells when a later one paths, and two enemies
## cannot walk into the same cell on the same turn.
func run_turn() -> void:
	await _player.get_tree().create_timer(ENEMY_TURN_DELAY).timeout

	for enemy in _enemies:
		if not enemy.is_alive():
			continue
		if not _player.is_alive():
			break

		if Combat.distance(enemy.grid_pos, _player.grid_pos) > enemy.stats.attack_range:
			var blockers := Combat.living_enemy_cells(_enemies, enemy)
			blockers.append(_player.grid_pos)
			var target := _grid.adjacent_cell_near(
				_player.grid_pos, enemy.grid_pos, blockers
			)
			var path: Array[Vector2i] = _grid.compute_path_for(
				enemy.grid_pos, target, blockers, enemy.stats.move_range
			)
			if path.size() > 1:
				await enemy.move_along(path)

		if Combat.distance(enemy.grid_pos, _player.grid_pos) <= enemy.stats.attack_range:
			enemy.face_towards(_player.grid_pos)
			_weapon_fx.play_swing(enemy.position, enemy.facing)
			_player.take_damage(Combat.physical_damage(enemy.atk, _player.def))
