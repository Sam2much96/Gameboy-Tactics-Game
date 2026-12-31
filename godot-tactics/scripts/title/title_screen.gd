extends Control

# Mirrors src/titlescreen/titlescreen.c's run_titlescreen(): a 3-option
# START/CONTINUE/MULTIPLAYER menu navigated with the d-pad and confirmed
# with A, plus mouse clicks on the buttons (existing Godot behavior).
#
# The pointer sprite ($Control/Sprite2D) used to be driven from here, but
# it's now a TextureButton with its own mouse-follow script
# (title_screen_pointer.gd) — see that file. Keyboard-selected option
# feedback is now each Button's native focus outline instead of a hand icon
# tracking the selection.

const OPTION_MULTIPLAYER := 2
const OPTION_SETTINGS := 3

@onready var _buttons: Array[Button] = [
	$Control/VBoxContainer/Button,
	$Control/VBoxContainer/Button2,
	$Control/VBoxContainer/Button3,
	$Control/VBoxContainer/Button4,
]

## Scene transition targets, authored in resources/scene_paths.tres rather
## than as path literals in code.
@export var scene_paths: ScenePaths = preload("res://resources/scene_paths.tres")

var _index: int = 0
var _busy: bool = false
var _fade: FadeOverlay

func _ready() -> void:
	_fade = FadeOverlay.new()
	add_child(_fade)

	for i in _buttons.size():
		_buttons[i].pressed.connect(_on_option_chosen.bind(i))

	_buttons[_index].grab_focus()

## Handled in _input() and marked consumed so the focused Button's native
## ui_* navigation cannot also react to the same arrow/confirm press.
func _input(event: InputEvent) -> void:
	if _busy:
		return
	if event.is_action_pressed(InputActions.CURSOR_UP):
		get_viewport().set_input_as_handled()
		_index = max(_index - 1, 0)
		_buttons[_index].grab_focus()
	elif event.is_action_pressed(InputActions.CURSOR_DOWN):
		get_viewport().set_input_as_handled()
		_index = min(_index + 1, _buttons.size() - 1)
		_buttons[_index].grab_focus()
	elif event.is_action_pressed(InputActions.CONFIRM):
		get_viewport().set_input_as_handled()
		_on_option_chosen(_index)

func _on_option_chosen(i: int) -> void:
	if _busy:
		return
	_index = i
	_buttons[i].grab_focus()

	if i == OPTION_MULTIPLAYER:
		# Custom maps, played against the AI or a second player on the
		# same device (scripts/multiplayer/).
		_busy = true
		await _fade.fade_out()
		get_tree().change_scene_to_file(scene_paths.multiplayer_scene)
		return

	if i == OPTION_SETTINGS:
		_busy = true
		await _fade.fade_out()
		get_tree().change_scene_to_file(scene_paths.settings_scene)
		return

	# START and CONTINUE currently behave identically: GB has no save/load
	# implemented yet either (main.c has an explicit `Future:` TODO to
	# distinguish them once a save system exists).
	_busy = true
	CustomMatch.finish()
	LevelProgress.start_new_run()
	await _fade.fade_out()
	# The story intro asks the player's name, then starts the battle.
	get_tree().change_scene_to_file(scene_paths.name_entry_scene)
