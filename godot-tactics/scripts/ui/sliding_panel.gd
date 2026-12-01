class_name SlidingPanel
extends WindowPanel

## Shared slide-on/off-screen behavior for the WindowLayer's tile-painted
## panels. WindowPanel already handles the CanvasLayer/camera-zoom mismatch
## and measures painted tile height; this class adds the animation, the
## open/closed state and the `opened`/`closed` signals so UIPanel and
## DialogueUI don't each reimplement the same tween sequence.
##
## A panel enters from above the screen by default (UI_Menu). A subclass
## that should enter from below (Dialogue_UI) sets `_slide_from_bottom`
## before calling `super._ready()`.

signal opened
signal closed

const SLIDE_TIME := 0.35

## Fallback used only when a panel has no painted tiles yet.
const DEFAULT_FALLBACK_PANEL_HEIGHT_PX := 32.0

var is_open: bool = false

var _shown_position: Vector2
var _hidden_position: Vector2
var _sliding: bool = false
var _slide_from_bottom: bool = false


func _ready() -> void:
	_match_camera_zoom()

	_shown_position = _compute_shown_position()
	var edge := 1.0 if _slide_from_bottom else -1.0
	_hidden_position = _shown_position + Vector2(0, _panel_height() * scale.y * edge)

	position = _hidden_position
	visible = false
	is_open = false


## Override when "shown" is not the node's raw scene position. DialogueUI
## uses this to anchor its painted content to the bottom of the viewport.
func _compute_shown_position() -> Vector2:
	return position


## Override with the panel's own fallback height constant.
func _fallback_panel_height() -> float:
	return DEFAULT_FALLBACK_PANEL_HEIGHT_PX


## Height in pixels of whatever is actually painted, so slide distance
## follows the real artwork rather than a guessed constant.
func _panel_height() -> float:
	return _painted_height(_fallback_panel_height())


## Public API for callers that open/close the panel programmatically instead
## of simulating a menu key press. A failed action leaves the panel open.
func open() -> void:
	if not is_open and not _sliding:
		_slide_in()


func close() -> void:
	if is_open and not _sliding:
		_slide_out()


## Emits `opened` immediately, before the tween finishes, so listeners can
## suppress grid input for the whole animation. Subclasses hook
## `_on_slide_in_finished()` for work that needs the final position.
func _slide_in() -> void:
	_sliding = true
	is_open = true
	visible = true
	opened.emit()
	var tween := create_tween()
	tween.tween_property(self, "position", _shown_position, SLIDE_TIME) \
		.set_trans(Tween.TRANS_SINE).set_ease(Tween.EASE_OUT)
	await tween.finished
	_sliding = false
	_on_slide_in_finished()


func _slide_out() -> void:
	_sliding = true
	var tween := create_tween()
	tween.tween_property(self, "position", _hidden_position, SLIDE_TIME) \
		.set_trans(Tween.TRANS_SINE).set_ease(Tween.EASE_IN)
	await tween.finished
	visible = false
	is_open = false
	_sliding = false
	closed.emit()


## Hook for subclasses that need to react once the slide-in finishes.
func _on_slide_in_finished() -> void:
	pass
