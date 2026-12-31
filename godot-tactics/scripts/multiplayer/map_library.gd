class_name MapLibrary
extends RefCounted

## Saving and loading custom maps as text files (the CustomMap text format).
##
## - The player's own maps go in user://maps/, one NAME.txt per map. Names
##   are typed on the WriterUI keyboard, so they are letters only.
## - Built-in maps ship in res://Map/Custom/ (exports include them through
##   export_presets.cfg's include_filter, as they are not Godot resources).

const USER_DIR := "user://maps"
const BUILT_IN_DIR := "res://Map/Custom"

## Why the last load_map() or save_map() call failed ("" when it worked).
static var last_error := ""


## Every map that can be loaded: built-in ones first, then the player's,
## each sorted by name. Each entry is {"name": String, "path": String,
## "built_in": bool}.
static func list_maps() -> Array[Dictionary]:
	var maps: Array[Dictionary] = []
	for dir in [BUILT_IN_DIR, USER_DIR]:
		var files := DirAccess.get_files_at(dir)
		files.sort()
		for file in files:
			if file.get_extension().to_lower() == "txt":
				maps.append({
					"name": file.get_basename().replace("_", " ").to_upper(),
					"path": dir.path_join(file),
					"built_in": dir == BUILT_IN_DIR,
				})
	return maps


static func load_map(path: String) -> CustomMap:
	last_error = ""
	var text := FileAccess.get_file_as_string(path)
	if text.is_empty():
		last_error = "CANNOT READ MAP"
		return null
	var map := CustomMap.from_text(text)
	if map == null:
		last_error = CustomMap.last_error
	return map


## Saves `map` as user://maps/NAME.txt, replacing a map of the same name.
static func save_map(map: CustomMap, map_name: String) -> bool:
	last_error = ""
	var clean := clean_name(map_name)
	if clean.is_empty():
		last_error = "NAME IS LETTERS ONLY"
		return false
	DirAccess.make_dir_recursive_absolute(USER_DIR)
	var file := FileAccess.open(USER_DIR.path_join(clean + ".txt"), FileAccess.WRITE)
	if file == null:
		last_error = "CANNOT SAVE MAP"
		return false
	file.store_string(map.to_text())
	file.close()
	return true


## `map_name` reduced to letters, uppercase.
static func clean_name(map_name: String) -> String:
	var clean := ""
	for character in map_name.to_upper():
		if character >= "A" and character <= "Z":
			clean += character
	return clean
