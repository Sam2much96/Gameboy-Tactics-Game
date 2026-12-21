class_name MagicFx
extends Sprite2D
## Spell-hit effect: a shared prop that BattleActions plays on the target of
## the player's MAGIC attack. magic_1_fx.png is 6 frames of 16x16, played once
## from first to last, then hidden again.

const FRAME_TIME := 0.07  # 6 frames -> ~0.42s burst

## Emitted as a burst starts playing (BattleManager shakes the camera on it).
signal burst_started

var _playing: bool = false

func _ready() -> void:
	visible = false
	frame = 0

func play_at(at_position: Vector2) -> void:
	if _playing:
		return
	_playing = true
	position = at_position
	visible = true
	burst_started.emit()
	for f in hframes:
		frame = f
		await get_tree().create_timer(FRAME_TIME).timeout
	visible = false
	_playing = false
