class_name BattleOutcome
extends RefCounted

## End-of-battle presentation and scene transition: defeat feedback, the
## final announcement, the full-screen result illustration, the white fade,
## and the return to the title screen. Kept separate from BattleManager so the
## turn loop does not own presentation timing.

## How long the victory/defeat illustration stays on screen before the battle
## fades back to the title screen.
const RESULT_SCREEN_TIME := 5.0

var _host: Node
var _dialogue: DialogueUI
var _fade: FadeOverlay
var _title_scene_path: String
var _battle_scene_path: String


func _init(
	host: Node,
	dialogue: DialogueUI,
	fade: FadeOverlay,
	title_scene_path: String,
	battle_scene_path: String
) -> void:
	_host = host
	_dialogue = dialogue
	_fade = fade
	_title_scene_path = title_scene_path
	_battle_scene_path = battle_scene_path


## A map won but not the last one: announce it and show the result
## illustration like any win, then reload the battle scene, which builds
## itself on LevelProgress's next map.
func next_map(message: String) -> void:
	await _dialogue.announce(message)
	await _show_result_then(_battle_scene_path)


## `defeated` is whichever side just hit 0 HP — null for the WON case, since
## each enemy already gets its own defeat feedback when it dies. The GAME OVER
## case still passes the player, since there is only ever one player unit.
## `scene_path` is where to go afterwards; "" means the title screen.
func finish(message: String, defeated: Unit = null, scene_path := "") -> void:
	if defeated:
		await defeated.play_defeat()
	await _dialogue.announce(message)
	await _show_result_then(scene_path if not scene_path.is_empty() else _title_scene_path)


## Every outcome, a won map included, shows the same illustration
## full-screen for RESULT_SCREEN_TIME seconds; then the usual white fade takes
## the game to `scene_path` (the title screen, or the battle on the next map).
func _show_result_then(scene_path: String) -> void:
	var result := ResultScreen.new()
	_host.add_child(result)
	await result.show_result()
	await _host.get_tree().create_timer(RESULT_SCREEN_TIME).timeout

	await _fade.fade_out()
	_host.get_tree().change_scene_to_file(scene_path)
