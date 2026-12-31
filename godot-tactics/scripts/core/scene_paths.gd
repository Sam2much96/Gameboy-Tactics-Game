class_name ScenePaths
extends Resource

## Scene transition targets, kept in resources/scene_paths.tres so the
## battle/title scenes are data rather than path literals in scripts or
## hardcoded on individual nodes.

@export_file("*.tscn") var title_scene: String
@export_file("*.tscn") var battle_scene: String
@export_file("*.tscn") var settings_scene: String
## Where START on the title screen goes: the story intro and name entry,
## which then starts the battle. The default holds even if the .tres is saved
## without this property.
@export_file("*.tscn") var name_entry_scene: String = "res://scenes/name_entry.tscn"
## The Multiplayer screen (custom maps: generate, edit, codes, play), opened
## from the title screen and returned to after a custom battle.
@export_file("*.tscn") var multiplayer_scene: String = "res://scenes/multiplayer.tscn"
## Folder of map scenes (TileMaps cut from the battle tileset) — see the
## LevelProgress autoload.
@export_dir var maps_dir: String
## The order the maps are played in, by file name in maps_dir. A map that is
## not listed here plays after the listed ones, in file-name order; a listed
## file that does not exist is skipped. The default is the game's order, so
## it holds even if the .tres is saved without this property.
@export var map_order: PackedStringArray = [
	"Grassy_Map.tscn", "Desert_Map.tscn", "Water_Map.tscn", "Dungeon_Map.tscn"
]
