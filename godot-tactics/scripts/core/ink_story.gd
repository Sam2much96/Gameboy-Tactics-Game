class_name InkStory
extends RefCounted

## A small reader for the game's ink story (Dialogue/Dialog.ink).
##
## ink is inkle's narrative scripting language. The full ink runtime needs a
## plugin, so this reads the part of the language the story uses, straight
## from the .ink text:
##
## - `=== knot_name ===` starts a knot (a named section).
## - A plain line is one line of narration. `{name}` in it is replaced with
##   that variable's value at the moment the line is shown.
## - `VAR name = "value"` (or a number) declares a variable.
## - A line that is only a tag, `# name`, is a command for the game (for
##   example `# ask_name` opens the name entry screen). next() returns it as
##   a tag so the caller can act on it.
## - `-> knot_name` continues in another knot; `-> END` or `-> DONE` ends.
## - `//` starts a comment line. Blank lines are ignored.
##
## Use: start("knot"), then call next() until it returns an empty
## Dictionary. Each step is {"text": "..."} or {"tag": "..."}.

const END_TARGETS: Array[String] = ["END", "DONE"]

## The story's variables, from its VAR lines; set_var() changes them.
var variables: Dictionary[String, Variant] = {}

## Each knot's lines, in order, after comments and blank lines are dropped.
var _knots: Dictionary[String, PackedStringArray] = {}
## Lines still to play in the knot being played.
var _queue: PackedStringArray = []
var _interpolation := RegEx.create_from_string("\\{(\\w+)\\}")


## Reads the story at `path` (a res:// path). Returns an empty story, and
## reports an error, when the file cannot be read.
static func load_file(path: String) -> InkStory:
	var story := InkStory.new()
	var file := FileAccess.open(path, FileAccess.READ)
	if file == null:
		push_error("Cannot read the story %s: %s" % [path, error_string(FileAccess.get_open_error())])
		return story
	story.parse(file.get_as_text())
	return story


## Reads ink source text into knots and variables. Lines before the first
## knot go in the knot named "".
func parse(source: String) -> void:
	_knots.clear()
	variables.clear()
	var knot := ""
	_knots[knot] = PackedStringArray()
	for raw in source.split("\n"):
		var line := raw.strip_edges()
		if line.is_empty() or line.begins_with("//"):
			continue
		if line.begins_with("=="):
			knot = line.replace("=", "").strip_edges()
			_knots[knot] = PackedStringArray()
		elif line.begins_with("VAR "):
			_parse_var(line.substr(4))
		else:
			_knots[knot].append(line)


func has_knot(knot: String) -> bool:
	return _knots.has(knot)


func set_var(name: String, value: Variant) -> void:
	variables[name] = value


## Starts playing `knot` from its first line. An unknown knot plays nothing.
func start(knot: String) -> void:
	if not has_knot(knot):
		push_warning("The story has no knot named %s" % knot)
		_queue = PackedStringArray()
		return
	_queue = _knots[knot].duplicate()


## The next step of the knot being played: {"text": line} with its
## variables filled in, {"tag": name} for a tag line, or {} at the end.
## Diverts are followed on the way.
func next() -> Dictionary:
	while not _queue.is_empty():
		var line := _queue[0]
		_queue.remove_at(0)
		if line.begins_with("->"):
			var target := line.substr(2).strip_edges()
			if target in END_TARGETS:
				_queue = PackedStringArray()
				return {}
			start(target)
			continue
		if line.begins_with("#"):
			return {"tag": line.substr(1).strip_edges()}
		return {"text": _fill_in(line)}
	return {}


func _parse_var(declaration: String) -> void:
	var parts := declaration.split("=", true, 1)
	if parts.size() != 2:
		return
	var value := parts[1].strip_edges()
	if value.begins_with("\"") and value.ends_with("\"") and value.length() >= 2:
		variables[parts[0].strip_edges()] = value.substr(1, value.length() - 2)
	elif value.is_valid_float():
		variables[parts[0].strip_edges()] = value.to_float()
	else:
		variables[parts[0].strip_edges()] = value


func _fill_in(line: String) -> String:
	var result := line
	for found in _interpolation.search_all(line):
		result = result.replace(found.get_string(), str(variables.get(found.get_string(1), "")))
	return result
