extends Node

## The game's story, read once from Dialogue/Dialog.ink. An autoload (Story),
## so the story's variables, such as the player's name, last the whole run
## across scene changes.
##
## Each map's narration is the knot named after the map's file name, in
## lowercase without ".tscn" (Map/Grassy_Map.tscn plays `grassy_map`).

const STORY_PATH := "res://Dialogue/Dialog.ink"

## Knot played after START, which asks the player's name.
const INTRO_KNOT := "intro"
## Knot played when the last map's boss falls.
const GAME_WON_KNOT := "game_won"
## Knot played when the player falls, before GAME OVER.
const GAME_OVER_KNOT := "game_over"
## The tag in the intro that opens the name entry screen.
const ASK_NAME_TAG := "ask_name"
## The story variable that holds the player's name.
const PLAYER_NAME_VAR := "player_name"

var ink: InkStory = InkStory.load_file(STORY_PATH)


## The player's name, as stored in the story's player_name variable.
var player_name: String:
	get:
		return str(ink.variables.get(PLAYER_NAME_VAR, ""))
	set(value):
		ink.set_var(PLAYER_NAME_VAR, value)


## The knot for the map scene at `map_path`, or "" when the story has none.
func knot_for_map(map_path: String) -> String:
	var knot := map_path.get_file().get_basename().to_lower()
	return knot if ink.has_knot(knot) else ""
