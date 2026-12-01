class_name EnemyUnit
extends Unit

# Simple enemy: paths toward the player and attacks when adjacent.
# GB's `struct GameCharacter enemy;` (src/main.c) was declared but never
# actually set up or drawn — this stands it up as a real opponent.

## Base stats loaded from a standalone resource instead of hardcoded here —
## see resources/enemy_stats.tres. @export also lets a specific scene
## instance override it via the Inspector if ever needed, while still
## defaulting to the shared resource file.
@export var stats: UnitStats = preload("res://resources/enemy_stats.tres")

func _ready() -> void:
	faction = Faction.ENEMY
	max_hp = stats.max_hp
	atk = stats.atk
	def = stats.def
	max_mp = stats.max_mp
	grid_pos = stats.start_cell
	super._ready()
