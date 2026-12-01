class_name PlayerUnit
extends Unit

# Mirrors src/characters/player_anim.c's direction table.

# GB's own player_anim.c currently aliases WALK/ATTACK frames back onto the
# 4 idle frames (WALK_FRAME_COUNT / ATTACK_FRAME_COUNT == 1, both pointing at
# GBTD_IDLE_*) because no extra walk/attack tiles exist yet in player.c. This
# table intentionally does the same rather than inventing frames that aren't
# in the source art — bump this once real walk/attack frames are added to
# 16x16_gameboy_animation.png (frames 4-6 are currently unused/reserved).
const DIR_FRAME := {
	Dir.DOWN: 0,
	Dir.LEFT: 1,
	Dir.RIGHT: 2,
	Dir.UP: 3,
}

## Base stats loaded from a standalone resource instead of hardcoded here —
## see resources/player_stats.tres. @export also lets a specific scene
## instance override it via the Inspector if ever needed, while still
## defaulting to the shared resource file.
@export var stats: UnitStats = preload("res://resources/player_stats.tres")

func _ready() -> void:
	faction = Faction.PLAYER
	max_hp = stats.max_hp
	atk = stats.atk
	def = stats.def
	max_mp = stats.max_mp
	grid_pos = stats.start_cell
	super._ready()

func _apply_frame() -> void:
	frame = DIR_FRAME[facing]

func walk_path(path: Array[Vector2i]) -> void:
	await move_along(path)

func play_attack() -> void:
	await get_tree().create_timer(0.3).timeout
