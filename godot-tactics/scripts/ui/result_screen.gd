class_name ResultScreen
extends CanvasLayer

# End-of-session illustration shared by both outcomes ("GAME WON" and
# "GAME OVER") — one image, shown full-screen over the battle before the
# return to the title screen. Kept in its own CanvasLayer (below FadeOverlay,
# which is layer 100) so the white fade can cover it on the way out.

const RESULT_IMAGE := preload("res://art/result_screen.png")
const FADE_TIME := 0.3

## Backdrop colour, authored in resources/ui_palette.tres.
@export var palette: UIPalette = preload("res://resources/ui_palette.tres")

var _root: Control

func _ready() -> void:
	layer = 50

	_root = Control.new()
	_root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_root.set_anchors_preset(Control.PRESET_FULL_RECT)
	_root.modulate.a = 0.0
	add_child(_root)

	var backdrop := ColorRect.new()
	# Matches the illustration's own dark-green border, so any sliver left
	# by rounding blends into the picture instead of showing as a bar.
	backdrop.color = palette.result_backdrop_color
	backdrop.mouse_filter = Control.MOUSE_FILTER_IGNORE
	backdrop.set_anchors_preset(Control.PRESET_FULL_RECT)
	_root.add_child(backdrop)

	var image := TextureRect.new()
	image.texture = RESULT_IMAGE
	image.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	image.mouse_filter = Control.MOUSE_FILTER_IGNORE
	image.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED
	image.set_anchors_preset(Control.PRESET_FULL_RECT)
	_root.add_child(image)

func show_result() -> void:
	var tween := create_tween()
	tween.tween_property(_root, "modulate:a", 1.0, FADE_TIME)
	await tween.finished
