extends Node

## Which map the current run is on. An autoload, so it survives the battle
## scene reloading between maps. The maps are every scene in
## ScenePaths.maps_dir, played in ScenePaths.map_order (then file-name order
## for any map not listed there): winning on one loads the
## next, and winning on the last one wins the game.

var scene_paths: ScenePaths = preload("res://resources/scene_paths.tres")

## Index into map_paths() of the map being played.
var map_index: int = 0


## Called when the player starts a game from the title screen.
func start_new_run() -> void:
	map_index = 0


## Every map scene in the maps folder, in play order: the files listed in
## ScenePaths.map_order first, then any others sorted by file name.
## ResourceLoader.list_directory() also lists them in exported builds, where
## scenes are stored remapped.
func map_paths() -> PackedStringArray:
	var files := PackedStringArray()
	for file in ResourceLoader.list_directory(scene_paths.maps_dir):
		if file.get_extension() == "tscn":
			files.append(file)
	files.sort()
	var ordered := PackedStringArray()
	for file in scene_paths.map_order:
		if file in files and not file in ordered:
			ordered.append(file)
	for file in files:
		if not file in ordered:
			ordered.append(file)
	var paths := PackedStringArray()
	for file in ordered:
		paths.append(scene_paths.maps_dir.path_join(file))
	return paths


func map_count() -> int:
	return map_paths().size()


## The map to play now, or null when the maps folder has none.
func current_map() -> PackedScene:
	var paths := map_paths()
	if paths.is_empty():
		push_error("No map scenes in %s" % scene_paths.maps_dir)
		return null
	return load(paths[clampi(map_index, 0, paths.size() - 1)])


## Moves on to the next map after a win. Returns false when the map just won
## was the last one, which means the whole run is won.
func advance() -> bool:
	if map_index + 1 >= map_count():
		return false
	map_index += 1
	return true
