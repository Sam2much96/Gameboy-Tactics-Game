class_name BattleSetup
extends RefCounted

## Scene-level setup for a battle: discovers the enemy roster and resolves
## starting cells before the first turn. Kept separate from BattleManager so
## the turn loop only has to coordinate turns, not scene layout.

## Every direct EnemyUnit child of `host`, in scene order. This is what lets
## the scene be duplicated (Enemy2, Enemy3, ...) without a script change per
## enemy added.
static func collect_enemies(host: Node) -> Array[EnemyUnit]:
	var enemies: Array[EnemyUnit] = []
	for child in host.get_children():
		if child is EnemyUnit:
			enemies.append(child)
	return enemies


## Gives the player and every enemy a unique, walkable starting cell. A
## start_cell copied from a UnitStats resource is respected unless it is
## off-grid, already taken, or sits on solid terrain (rock/water in the
## randomly chosen map); in that case the unit is nudged to the nearest free
## cell instead of stacking or spawning inside an obstacle. The player is
## placed first so it always has priority.
static func resolve_start_positions(
	player: Unit, enemies: Array[EnemyUnit], grid: TacticsGrid
) -> void:
	var occupied: Array[Vector2i] = []
	if not grid.is_walkable(player.grid_pos):
		player.grid_pos = grid.find_free_cell(player.grid_pos, occupied)
		player.position = player.grid_to_world(player.grid_pos)
	occupied.append(player.grid_pos)

	for enemy in enemies:
		if not grid.is_walkable(enemy.grid_pos) or enemy.grid_pos in occupied:
			enemy.grid_pos = grid.find_free_cell(enemy.grid_pos, occupied)
			enemy.position = enemy.grid_to_world(enemy.grid_pos)
		occupied.append(enemy.grid_pos)
