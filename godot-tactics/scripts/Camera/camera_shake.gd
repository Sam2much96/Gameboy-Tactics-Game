class_name CameraShake
extends Node

## Shakes its parent Camera2D for a moment: put it under the camera and call
## shake(). BattleManager calls it whenever a spell bursts (MagicFx's
## burst_started), the player's MAGIC and the boss's dark bolts alike.
##
## Only the camera's `offset` moves, never its `position`, so BattleCamera's
## follow, edge clamping and smoothing are untouched and the view settles back
## exactly where it was. Each jump is a whole number of world pixels, so the
## pixel art stays crisp while it shakes.

## How far the camera jumps at the start of a shake, in world pixels. It eases
## down to 0 over `duration`.
@export var strength := 3.0

## How long one shake lasts, in seconds.
@export var duration := 0.35

## Seconds between jumps. Lower is a faster, buzzier shake.
@export var interval := 0.03

var _camera: Camera2D
var _time_left := 0.0
var _until_jump := 0.0


func _ready() -> void:
	_camera = get_parent() as Camera2D
	if _camera == null:
		push_warning("CameraShake must be a child of a Camera2D.")
	set_process(false)


## Starts a shake, or restarts it at full strength if one is running.
func shake() -> void:
	if _camera == null:
		return
	_time_left = duration
	_until_jump = 0.0
	set_process(true)


func _process(delta: float) -> void:
	_time_left -= delta
	if _time_left <= 0.0:
		_camera.offset = Vector2.ZERO
		set_process(false)
		return

	_until_jump -= delta
	if _until_jump > 0.0:
		return
	_until_jump = interval

	var amount := strength * _time_left / duration
	_camera.offset = Vector2(
		randf_range(-amount, amount), randf_range(-amount, amount)
	).round()
