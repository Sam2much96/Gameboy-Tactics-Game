class_name BossUnit
extends EnemyUnit

## A boss enemy with an animated sprite sheet. character/Boss_2.png holds two
## sets of four 16x16 frames, each set ordered down, left, up, right. The
## boss shows the frame for the way it faces and switches between the two
## sets every `anim_frame_time` seconds, so it moves even while standing.
## Its stats come from its own UnitStats resource (resources/boss2_stats.tres),
## set on the scene that uses this script (scenes/enemies/boss_2.tscn).

## Frame inside one set for each facing.
const DIR_FRAME := {
	Dir.DOWN: 0,
	Dir.LEFT: 1,
	Dir.UP: 2,
	Dir.RIGHT: 3,
}

## Frames in one set (one per facing).
const FRAMES_PER_SET := 4

## Seconds each animation set stays on screen.
@export var anim_frame_time: float = 0.4

var _anim_set: int = 0
var _anim_time: float = 0.0


func _process(delta: float) -> void:
	var set_count := hframes / FRAMES_PER_SET
	if set_count < 2:
		return
	_anim_time += delta
	if _anim_time >= anim_frame_time:
		_anim_time -= anim_frame_time
		_anim_set = (_anim_set + 1) % set_count
		_apply_frame()


func _apply_frame() -> void:
	frame = DIR_FRAME[facing] + _anim_set * FRAMES_PER_SET
