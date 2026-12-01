extends Control

## Settings menu reached from the title screen. Both options write straight to
## the GameSettings autoload, so they take effect immediately and keep their
## values when this scene closes. Mouse, d-pad and confirm are all supported,
## matching the title screen's input style.

@onready var _music_button: Button = $Panel/Margin/VBox/MusicButton
@onready var _speed_slider: HSlider = $Panel/Margin/VBox/SpeedRow/SpeedSlider
@onready var _speed_value: Label = $Panel/Margin/VBox/SpeedRow/SpeedValue
@onready var _back_button: Button = $Panel/Margin/VBox/BackButton

@export var scene_paths: ScenePaths = preload("res://resources/scene_paths.tres")

var _controls: Array[Control] = []
var _index: int = 0
var _busy: bool = false
var _fade: FadeOverlay

func _ready() -> void:
	_fade = FadeOverlay.new()
	add_child(_fade)

	_controls = [_music_button, _speed_slider, _back_button]
	for i in _controls.size():
		_controls[i].focus_entered.connect(_on_focus_entered.bind(i))

	_music_button.pressed.connect(_toggle_music)
	_speed_slider.value_changed.connect(_on_speed_changed)
	_back_button.pressed.connect(_go_back)

	_sync_from_settings()
	_controls[_index].grab_focus()

	_busy = true
	_fade.snap_opaque()
	await _fade.fade_in()
	_busy = false

func _input(event: InputEvent) -> void:
	if _busy:
		return

	if event.is_action_pressed(InputActions.CURSOR_UP):
		get_viewport().set_input_as_handled()
		_select(_index - 1)
	elif event.is_action_pressed(InputActions.CURSOR_DOWN):
		get_viewport().set_input_as_handled()
		_select(_index + 1)
	elif event.is_action_pressed(InputActions.CURSOR_LEFT):
		get_viewport().set_input_as_handled()
		_adjust_speed(-1)
	elif event.is_action_pressed(InputActions.CURSOR_RIGHT):
		get_viewport().set_input_as_handled()
		_adjust_speed(1)
	elif event.is_action_pressed(InputActions.CONFIRM):
		get_viewport().set_input_as_handled()
		_activate(_index)

func _select(i: int) -> void:
	_index = clampi(i, 0, _controls.size() - 1)
	_controls[_index].grab_focus()

func _on_focus_entered(i: int) -> void:
	_index = i

func _activate(i: int) -> void:
	if i == 0:
		_toggle_music()
	elif i == 2:
		_go_back()

func _adjust_speed(direction: int) -> void:
	if _controls[_index] != _speed_slider:
		return
	_speed_slider.value += direction * _speed_slider.step

func _toggle_music() -> void:
	GameSettings.toggle_music()
	_update_music_text()

func _on_speed_changed(value: float) -> void:
	GameSettings.set_game_speed(value)
	_update_speed_text()
	if not is_equal_approx(_speed_slider.value, GameSettings.game_speed):
		_speed_slider.set_value_no_signal(GameSettings.game_speed)

func _sync_from_settings() -> void:
	_update_music_text()
	_speed_slider.set_value_no_signal(GameSettings.game_speed)
	_update_speed_text()

func _update_music_text() -> void:
	_music_button.text = "MUSIC: %s" % ("ON" if GameSettings.music_enabled else "OFF")

func _update_speed_text() -> void:
	_speed_value.text = "%.1fx" % GameSettings.game_speed

func _go_back() -> void:
	if _busy:
		return
	_busy = true
	await _fade.fade_out()
	get_tree().change_scene_to_file(scene_paths.title_scene)
