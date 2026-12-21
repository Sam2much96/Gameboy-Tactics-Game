extends Node

## The scene between the title screen and the first battle
## (scenes/name_entry.tscn). It plays the story's intro in the narration box;
## when the intro reaches its `# ask_name` tag, the narration box is hidden and
## the writer (UI/WriterUI.tscn) asks for the player's name. END stores the
## name in the story (Story.player_name) and the intro goes on, then the
## first battle starts.

## Used when the player presses END without typing anything.
const DEFAULT_NAME := "Hero"

@export var scene_paths: ScenePaths = preload("res://resources/scene_paths.tres")

@onready var _narration_layer: CanvasLayer = $NarrationUI
@onready var _narration = $NarrationUI/Node2D
@onready var _writer_layer: CanvasLayer = $WriterUI
@onready var _writer = $WriterUI/Node2D

var _fade: FadeOverlay


func _ready() -> void:
	_writer_layer.visible = false
	_fade = FadeOverlay.new()
	add_child(_fade)
	_fade.snap_opaque()
	await _fade.fade_in()
	await _narration.play_knot(Story.INTRO_KNOT, _on_tag)
	await _fade.fade_out()
	get_tree().change_scene_to_file(scene_paths.battle_scene)


func _on_tag(tag: String) -> void:
	if tag != Story.ASK_NAME_TAG:
		return
	_narration_layer.visible = false
	_writer_layer.visible = true
	_writer.text = ""
	_writer.focus_first_key()
	var typed: String = (await _writer.text_submitted).strip_edges()
	Story.player_name = typed if not typed.is_empty() else DEFAULT_NAME
	_writer_layer.visible = false
	_narration_layer.visible = true
