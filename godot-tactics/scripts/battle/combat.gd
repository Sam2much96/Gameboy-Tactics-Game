class_name Combat
extends RefCounted

# Pure combat helpers shared by BattleActions and EnemyAI. Keeping
# these free of node/scene references makes them easy to reuse and test,
# and avoids each caller re-implementing the same distance/occupancy rules.

## Manhattan distance between two grid cells.
static func distance(a: Vector2i, b: Vector2i) -> int:
	return abs(a.x - b.x) + abs(a.y - b.y)


## Damage from a basic physical hit: attack minus defence, never below 1.
## Shared by the player's ATTACK and every enemy's retaliation so both sides
## cannot drift apart on the same rule.
static func physical_damage(attack: int, defence: int) -> int:
	return max(1, attack - defence)


## Percent of full damage an attack keeps after walking `steps_moved` tiles
## earlier in the turn: `penalty` percent less per tile, never below
## `min_potency`.
static func attack_potency(steps_moved: int, penalty: int, min_potency: int) -> int:
	return maxi(min_potency, 100 - steps_moved * penalty)


## `damage` scaled to `potency` percent, rounded, never below 1.
static func scaled_damage(damage: int, potency: int) -> int:
	return maxi(1, roundi(damage * potency / 100.0))


## Nearest living enemy to `from` by grid distance (ties broken by array
## order) — null only if every enemy is already dead, which shouldn't happen
## mid-battle since all_enemies_defeated() ends things first.
static func nearest_enemy(from: Vector2i, enemies: Array[EnemyUnit]) -> EnemyUnit:
	var nearest: EnemyUnit = null
	var nearest_dist := -1
	for enemy in enemies:
		if not enemy.is_alive():
			continue
		var enemy_dist := distance(from, enemy.grid_pos)
		if nearest == null or enemy_dist < nearest_dist:
			nearest = enemy
			nearest_dist = enemy_dist
	return nearest


## Grid cells every living enemy occupies, used as pathfinding blockers.
## `excluding` leaves one specific enemy out of its own list when it's that
## enemy's turn to path (so it doesn't treat its own current cell as solid).
static func living_enemy_cells(enemies: Array[EnemyUnit], excluding: EnemyUnit = null) -> Array[Vector2i]:
	var cells: Array[Vector2i] = []
	for enemy in enemies:
		if enemy.is_alive() and enemy != excluding:
			cells.append(enemy.grid_pos)
	return cells


static func all_enemies_defeated(enemies: Array[EnemyUnit]) -> bool:
	for enemy in enemies:
		if enemy.is_alive():
			return false
	return true
