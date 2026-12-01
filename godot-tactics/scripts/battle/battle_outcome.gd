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


func _init(
	host: Node, dialogue: DialogueUI, fade: FadeOverlay, title_scene_path: String
) -> void:
	_host = host
	_dialogue = dialogue
	_fade = fade
	_title_scene_path = title_scene_path


## `defeated` is whichever side just hit 0 HP — null for the WON case, since
## each enemy already gets its own defeat feedback when it dies. The GAME OVER
## case still passes the player, since there is only ever one player unit.
func finish(message: String, defeated: Unit = null) -> void:
	if defeated:
		await defeated.play_defeat()
	await _dialogue.announce(message)

	# Win or loss, the same end-of-session illustration is shown full-screen
	# for RESULT_SCREEN_TIME seconds, then the usual white fade takes it back
	# to the title screen.
	var result := ResultScreen.new()
	_host.add_child(result)
	await result.show_result()
	await _host.get_tree().create_timer(RESULT_SCREEN_TIME).timeout

	await _fade.fade_out()
	_host.get_tree().change_scene_to_file(_title_scene_path)
