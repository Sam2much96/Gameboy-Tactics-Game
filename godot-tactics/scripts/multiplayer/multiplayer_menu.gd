extends Node2D

## The Multiplayer screen (scenes/multiplayer.tscn), opened from the title
## screen's MULTIPLAYER. It holds one CustomMap (CustomMatch.map, so the same
## map is back after a battle for a rematch) and lets the players:
##
## - NEW MAP: generate a random map (MapGenerator).
## - Edit it: pick a tool (ROCK, HERO, MONSTER, CHEST), then tap or confirm
##   cells on the board. ROCK turns ground into rock and back, HERO moves the
##   hero, MONSTER adds or removes a monster, CHEST places or removes the
##   chest. THEME changes the look (grass, desert, dungeon).
## - SHOW CODE: the map's password (MapCode), also copied to the clipboard.
##   ENTER CODE: type a friend's code on the WriterUI keyboard to get their map.
## - SAVE / LOAD: maps as text files (MapLibrary), named on the WriterUI
##   keyboard; LOAD also lists the built-in maps.
## - VS CPU / 2 PLAYER: play the map against the game's AI, or with a second
##   player controlling the monsters on the same device (MonsterController).
##
## The board preview is a real TacticsGrid with the same tiles as the battle.
## The buttons take taps and clicks only (no keyboard focus), so the arrow
## keys and Enter stay on the board's cursor for editing.

const FONT := preload("res://Fonts/TacticsPixel.ttf")
const WRITER_SCENE := preload("res://UI/WriterUI.tscn")
const TERRAIN_TILESET := preload("res://resources/terrain_tileset.tres")

const HERO_TEXTURE := preload("res://character/16x16_gameboy_animation.png")
const MONSTER_TEXTURES: Array[Texture2D] = [
	preload("res://character/Enemy1.png"), preload("res://character/boss_1.png")
]
const CHEST_TEXTURE := preload("res://weapons/treasure_chest.png")

## The Game Boy palette the UI is drawn in, darkest first.
const DARK := Color("081820")
const MID := Color("386850")
const LIGHT := Color("a8c888")
const PALE := Color("e8f8c0")

## TacticsPixel is drawn on an 8-pixel grid: multiples of 8 stay crisp.
const FONT_SIZE := 24
const SMALL_FONT_SIZE := 16

## Where the board preview goes, in screen pixels (left of the buttons).
const BOARD_AREA := Rect2(24, 64, 744, 520)

## Longest code ENTER CODE takes, and longest map name SAVE takes.
const MAX_CODE_LENGTH := 60
const MAX_NAME_LENGTH := 8

enum Tool { ROCK, HERO, MONSTER, CHEST }
const TOOL_NAMES: Array[String] = ["ROCK", "HERO", "MONSTER", "CHEST"]

@export var scene_paths: ScenePaths = preload("res://resources/scene_paths.tres")

var _map: CustomMap
var _tool: Tool = Tool.ROCK
var _rng := RandomNumberGenerator.new()
var _busy := false

var _grid: TacticsGrid
var _units: Node2D
var _ui: CanvasLayer
var _title: Label
var _message: Label
var _theme_button: Button
var _overlay: CanvasLayer
var _top_message: Label
var _fade: FadeOverlay
var _ui_theme: Theme


func _ready() -> void:
	_rng.randomize()
	_ui_theme = _make_theme()
	_build_background()
	_build_board()
	_build_buttons()
	_build_overlay_layer()

	_map = CustomMatch.map
	if _map == null:
		_map = MapGenerator.generate(_rng)
	_show_map()

	_fade = FadeOverlay.new()
	add_child(_fade)
	_fade.snap_opaque()
	await _fade.fade_in()


# --- The map and the board -------------------------------------------------

## Makes `_map` the shown map (and CustomMatch's, so it survives a battle),
## and redraws the board, the units and the title line.
func _show_map() -> void:
	CustomMatch.map = _map
	_grid.load_custom_map(_map)
	var scale := maxf(1.0, floorf(minf(
		BOARD_AREA.size.x / (_map.size.x * TacticsGrid.CELL_PX),
		BOARD_AREA.size.y / (_map.size.y * TacticsGrid.CELL_PX)
	)))
	_grid.scale = Vector2(scale, scale)
	var board_px := Vector2(_map.size * TacticsGrid.CELL_PX) * scale
	_grid.position = (BOARD_AREA.position + (BOARD_AREA.size - board_px) / 2.0).round()
	_draw_units()
	_title.text = "%s  %dx%d" % [CustomMap.THEME_NAMES[_map.theme], _map.size.x, _map.size.y]
	_theme_button.text = "THEME " + CustomMap.THEME_NAMES[_map.theme]
	_show_status()


func _draw_units() -> void:
	for child in _units.get_children():
		child.queue_free()
	if _map.has_hero():
		_add_unit_sprite(HERO_TEXTURE, 7, _map.hero)
	for i in _map.monsters.size():
		_add_unit_sprite(MONSTER_TEXTURES[i % MONSTER_TEXTURES.size()], 4, _map.monsters[i])
	if _map.has_chest():
		_add_unit_sprite(CHEST_TEXTURE, 2, _map.chest)


func _add_unit_sprite(texture: Texture2D, frames: int, cell: Vector2i) -> void:
	var sprite := Sprite2D.new()
	sprite.texture = texture
	sprite.hframes = frames
	sprite.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	sprite.position = TacticsGrid.grid_to_world(cell)
	_units.add_child(sprite)


## The status line: what the map still needs, or that it is ready.
func _show_status() -> void:
	var problem := _map.problems()
	_say(problem if not problem.is_empty() else "READY TO PLAY")


func _say(text: String) -> void:
	_message.text = text


func _on_cell_confirmed(cell: Vector2i) -> void:
	if _busy or not _map.in_bounds(cell):
		return
	var unit := _map.unit_at(cell)
	match _tool:
		Tool.ROCK:
			if not unit.is_empty():
				_say("A UNIT STANDS THERE")
				return
			_map.set_rock(cell, not _map.is_rock(cell))
		Tool.HERO:
			if unit == CustomMap.HERO:
				return
			if not _can_place(cell, unit):
				return
			_map.hero = cell
		Tool.MONSTER:
			if unit == CustomMap.MONSTER:
				_map.monsters.erase(cell)
			elif _map.monsters.size() >= CustomMap.MAX_MONSTERS:
				_say("%d MONSTERS AT MOST" % CustomMap.MAX_MONSTERS)
				return
			elif _can_place(cell, unit):
				_map.monsters.append(cell)
			else:
				return
		Tool.CHEST:
			if unit == CustomMap.CHEST:
				_map.chest = Vector2i(-1, -1)
			elif _can_place(cell, unit):
				_map.chest = cell
			else:
				return
	# Repaint in place: the board size and the cursor stay as they are.
	var cursor := _grid.cursor_cell
	_show_map()
	_grid.place_cursor(cursor)


## Whether a unit can be put on `cell`: on ground, with nothing else there.
func _can_place(cell: Vector2i, unit: String) -> bool:
	if _map.is_rock(cell):
		_say("UNITS NEED GROUND")
		return false
	if not unit.is_empty():
		_say("A UNIT STANDS THERE")
		return false
	return true


# --- Buttons ------------------------------------------------------------------

func _on_new_map() -> void:
	_map = MapGenerator.generate(_rng)
	_show_map()


func _on_theme() -> void:
	_map.theme = ((_map.theme + 1) % CustomMap.THEME_NAMES.size()) as CustomMap.MapTheme
	_show_map()


func _on_show_code() -> void:
	var problem := _map.problems()
	if not problem.is_empty():
		_say(problem)
		return
	var code := MapCode.encode(_map)
	var lines := PackedStringArray(["MAP CODE", "", _wrap_code(MapCode.pretty(code))])
	if DisplayServer.has_feature(DisplayServer.FEATURE_CLIPBOARD):
		DisplayServer.clipboard_set(MapCode.pretty(code))
		lines.append_array(["", "COPIED TO CLIPBOARD"])
	_show_popup("\n".join(lines), [["OK", _close_popup]])


## A pretty code broken into lines of 4 groups, so it reads like a password.
func _wrap_code(pretty: String) -> String:
	var groups := pretty.split(" ")
	var lines := PackedStringArray()
	for start in range(0, groups.size(), 4):
		lines.append(" ".join(groups.slice(start, start + 4)))
	return "\n".join(lines)


func _on_enter_code() -> void:
	var writer := _open_writer("Code", MAX_CODE_LENGTH, 3, 15)
	while true:
		var typed: String = await writer.text_submitted
		if typed.strip_edges().is_empty():
			break
		var map := MapCode.decode(typed)
		if map != null:
			_map = map
			_close_writer(writer)
			_show_map()
			_say("CODE LOADED")
			return
		# Keep what was typed, so a typo can be fixed rather than retyped.
		_top_message.text = MapCode.last_error
	_close_writer(writer)


func _on_save() -> void:
	var writer := _open_writer("Name", MAX_NAME_LENGTH, 0, 0)
	var typed: String = await writer.text_submitted
	_close_writer(writer)
	if typed.strip_edges().is_empty():
		return
	if MapLibrary.save_map(_map, typed):
		_say("SAVED AS " + MapLibrary.clean_name(typed))
	else:
		_say(MapLibrary.last_error)


func _on_load() -> void:
	var choices: Array = []
	for entry in MapLibrary.list_maps():
		var label: String = entry["name"]
		if entry["built_in"]:
			label += " *"
		choices.append([label, _load_from.bind(entry["path"])])
	choices.append(["BACK", _close_popup])
	var text := "LOAD MAP" if choices.size() > 1 else "LOAD MAP\n\nNO SAVED MAPS YET"
	_show_popup(text + "\n\n* BUILT IN", choices, true)


func _load_from(path: String) -> void:
	_close_popup()
	var map := MapLibrary.load_map(path)
	if map == null:
		_say(MapLibrary.last_error)
		return
	_map = map
	_show_map()


func _on_play(two_player: bool) -> void:
	var problem := _map.problems()
	if not problem.is_empty():
		_say(problem)
		return
	_busy = true
	CustomMatch.start(_map, two_player)
	await _fade.fade_out()
	get_tree().change_scene_to_file(scene_paths.battle_scene)


func _on_back() -> void:
	_busy = true
	CustomMatch.finish()
	await _fade.fade_out()
	get_tree().change_scene_to_file(scene_paths.title_scene)


func _on_tool(tool: Tool) -> void:
	_tool = tool


# --- WriterUI and pop-ups -----------------------------------------------------

## Shows the WriterUI keyboard over the screen, empty, taking up to
## `max_length` letters, and returns its writer (the node that emits
## text_submitted). END with nothing typed means "cancel".
func _open_writer(placeholder: String, max_length: int, group: int, tail: int) -> Node:
	_busy = true
	_grid.input_enabled = false
	_ui.visible = false
	_top_message.text = ""
	var layer := WRITER_SCENE.instantiate() as CanvasLayer
	layer.layer = 10
	var writer := layer.get_node("Node2D")
	writer.placeholder = placeholder
	writer.max_length = max_length
	writer.display_group = group
	writer.display_tail = tail
	add_child(layer)
	writer.text = ""
	return writer


func _close_writer(writer: Node) -> void:
	writer.get_parent().queue_free()
	_top_message.text = ""
	_ui.visible = true
	_grid.input_enabled = true
	_busy = false


## A centred pop-up with `text` and one button per [label, callable] in
## `buttons`. `scroll` puts the buttons in a scrolling list (LOAD).
func _show_popup(text: String, buttons: Array, scroll := false) -> void:
	_close_popup()
	_busy = true
	_grid.input_enabled = false
	_overlay.visible = true

	var dim := ColorRect.new()
	dim.color = Color(DARK, 0.6)
	dim.set_anchors_preset(Control.PRESET_FULL_RECT)
	dim.mouse_filter = Control.MOUSE_FILTER_STOP
	_overlay.add_child(dim)

	var panel := PanelContainer.new()
	panel.theme = _ui_theme
	panel.add_theme_stylebox_override("panel", _box(PALE, DARK, 4, 24))
	var column := VBoxContainer.new()
	column.add_theme_constant_override("separation", 8)
	panel.add_child(column)
	var label := Label.new()
	label.text = text
	label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	column.add_child(label)

	var list: Container = column
	if scroll:
		var scroller := ScrollContainer.new()
		scroller.custom_minimum_size = Vector2(420, 300)
		scroller.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
		column.add_child(scroller)
		list = VBoxContainer.new()
		list.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		list.add_theme_constant_override("separation", 6)
		scroller.add_child(list)
	for entry in buttons:
		list.add_child(_make_button(entry[0], entry[1], true))
	_overlay.add_child(panel)
	# Centre once the panel knows its size.
	await get_tree().process_frame
	if is_instance_valid(panel):
		panel.position = ((get_viewport().get_visible_rect().size - panel.size) / 2.0).round()


func _close_popup() -> void:
	for child in _overlay.get_children():
		if child != _top_message:
			child.queue_free()
	_grid.input_enabled = true
	_busy = false


# --- Building the screen ------------------------------------------------------

func _build_background() -> void:
	var layer := CanvasLayer.new()
	layer.layer = -1
	add_child(layer)
	var background := ColorRect.new()
	background.color = PALE
	background.set_anchors_preset(Control.PRESET_FULL_RECT)
	background.mouse_filter = Control.MOUSE_FILTER_IGNORE
	layer.add_child(background)


func _build_board() -> void:
	_grid = TacticsGrid.new()
	_grid.tile_set = TERRAIN_TILESET
	# Layer 1 is the cursor and highlight overlay, as in scenes/main.tscn.
	_grid.add_layer(-1)
	_grid.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	add_child(_grid)
	_units = Node2D.new()
	_grid.add_child(_units)
	_grid.confirm_pressed.connect(_on_cell_confirmed)


func _build_buttons() -> void:
	_ui = CanvasLayer.new()
	add_child(_ui)
	var root := Control.new()
	root.theme = _ui_theme
	root.set_anchors_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_ui.add_child(root)

	_title = Label.new()
	_title.position = Vector2(BOARD_AREA.position.x, 20)
	root.add_child(_title)
	_message = Label.new()
	_message.position = Vector2(BOARD_AREA.position.x, BOARD_AREA.end.y + 16)
	root.add_child(_message)

	var column := VBoxContainer.new()
	column.position = Vector2(792, 16)
	column.custom_minimum_size = Vector2(336, 0)
	column.add_theme_constant_override("separation", 6)
	root.add_child(column)

	var tools := GridContainer.new()
	tools.columns = 2
	tools.add_theme_constant_override("h_separation", 6)
	tools.add_theme_constant_override("v_separation", 6)
	column.add_child(tools)
	var group := ButtonGroup.new()
	for tool in TOOL_NAMES.size():
		var button := _make_button(TOOL_NAMES[tool], _on_tool.bind(tool))
		button.toggle_mode = true
		button.button_group = group
		button.button_pressed = tool == _tool
		button.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		tools.add_child(button)

	column.add_child(_make_button("NEW MAP", _on_new_map))
	_theme_button = _make_button("THEME", _on_theme)
	column.add_child(_theme_button)
	column.add_child(_make_button("SHOW CODE", _on_show_code))
	column.add_child(_make_button("ENTER CODE", _on_enter_code))
	column.add_child(_make_button("SAVE", _on_save))
	column.add_child(_make_button("LOAD", _on_load))
	column.add_child(_make_button("VS CPU", _on_play.bind(false)))
	column.add_child(_make_button("2 PLAYER", _on_play.bind(true)))
	column.add_child(_make_button("BACK", _on_back))


func _build_overlay_layer() -> void:
	_overlay = CanvasLayer.new()
	_overlay.layer = 5
	add_child(_overlay)
	# Errors while the WriterUI keyboard is open show here, under it.
	var top := CanvasLayer.new()
	top.layer = 11
	add_child(top)
	_top_message = Label.new()
	_top_message.theme = _ui_theme
	_top_message.position = Vector2(24, 608)
	top.add_child(_top_message)


## A screen button runs `action` when pressed, unless a pop-up or the
## keyboard is open (`_busy`); a pop-up's own buttons pass `in_popup`.
func _make_button(text: String, action: Callable, in_popup := false) -> Button:
	var button := Button.new()
	button.text = text
	button.focus_mode = Control.FOCUS_NONE
	button.pressed.connect(func() -> void:
		if in_popup or not _busy:
			action.call()
	)
	return button


## The screen's Game Boy-styled Theme: the pixel font, dark text, and
## bordered buttons that turn dark when pressed or selected.
func _make_theme() -> Theme:
	var theme := Theme.new()
	theme.default_font = FONT
	theme.default_font_size = FONT_SIZE
	theme.set_color("font_color", "Label", DARK)
	for state in ["font_color", "font_hover_color", "font_focus_color", "font_disabled_color"]:
		theme.set_color(state, "Button", DARK)
	theme.set_color("font_pressed_color", "Button", PALE)
	theme.set_color("font_hover_pressed_color", "Button", PALE)
	theme.set_stylebox("normal", "Button", _box(LIGHT, DARK, 3, 8))
	theme.set_stylebox("hover", "Button", _box(PALE, DARK, 3, 8))
	theme.set_stylebox("pressed", "Button", _box(MID, DARK, 3, 8))
	theme.set_stylebox("hover_pressed", "Button", _box(MID, DARK, 3, 8))
	theme.set_stylebox("disabled", "Button", _box(LIGHT, MID, 3, 8))
	theme.set_stylebox("focus", "Button", StyleBoxEmpty.new())
	return theme


func _box(fill: Color, border: Color, width: int, margin: int) -> StyleBoxFlat:
	var box := StyleBoxFlat.new()
	box.bg_color = fill
	box.border_color = border
	box.set_border_width_all(width)
	box.content_margin_left = margin
	box.content_margin_right = margin
	box.content_margin_top = margin / 2
	box.content_margin_bottom = margin / 2
	return box
