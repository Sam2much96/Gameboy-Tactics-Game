extends Node

## The custom-map battle Multiplayer has set up (the CustomMatch autoload).
## It lives across scene changes, so the battle scene can read which map to
## build and who controls the monsters, and the Multiplayer screen still
## shows the same map after the battle, ready for a rematch.

## The map being edited on the Multiplayer screen, and played when `active`.
var map: CustomMap = null

## True from PLAY on the Multiplayer screen until the battle ends: the battle
## scene builds `map` instead of the story's next map.
var active := false

## True when a second player controls the monsters (local, taking turns),
## false when the game's AI does.
var two_player := false


func start(custom_map: CustomMap, with_second_player: bool) -> void:
	map = custom_map
	two_player = with_second_player
	active = true


## Back to the story: the next battle uses LevelProgress's maps again. The
## map is kept for when the Multiplayer screen opens next.
func finish() -> void:
	active = false
