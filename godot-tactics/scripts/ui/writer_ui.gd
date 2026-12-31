extends TileMapLayer

## The writer UI (UI/WriterUI.tscn): a Game Boy-style name entry screen.
##
## Every Button under VBoxContainer (one HBoxContainer per row) is a key, and
## the script adds an END key in the shortest row's free slot: pressing it
## calls submit(), which is how the player finishes typing. A
## hand pointer, added by this script, points at the key that has focus. Arrow
## keys move it around the grid, moving the mouse over a key moves it there,
## and Enter/Space or a click types that key. Backspace (or Escape) deletes
## the last character. The Label above the grid shows the text as it is typed.
##
## The text is kept in the exported `text` variable, so other nodes can read
## it, and it is also sent to them:
## - `text_changed` is emitted on every change, and `text_submitted` when the
##   player confirms with submit().
## - Each node in `receivers` gets the text written into its
##   `receiver_property` (for example a Label's `text`) on every change.

## Emitted whenever the typed text changes.
signal text_changed(new_text: String)
## Emitted by submit(), when the player is done typing.
signal text_submitted(final_text: String)

## The typed text. Setting it from code or the Inspector also updates the
## label and the receivers.
@export var text: String = "":
	set(value):
		text = value.substr(0, max_length) if max_length > 0 else value
		_show_text()
		_send_to_receivers()
		text_changed.emit(text)

## Most characters that can be typed (0 for no limit).
@export var max_length: int = 8

## Nodes that get the text whenever it changes, written into
## `receiver_property` on each of them.
@export var receivers: Array[Node] = []
## The property set on each receiver, such as `text` on a Label.
@export var receiver_property: StringName = &"text"

## Adds the END key that finishes typing (see submit()).
@export var add_end_key: bool = true
## The END key's label.
@export var end_key_text: String = "END"

## Shows the text in groups of this many characters with a space between
## (0 shows it as typed). Map codes use 3, to match how they are shown.
@export var display_group: int = 0
## Shows only the last this many characters of the (grouped) text, so a long
## code still fits the label's box (0 shows all of it).
@export var display_tail: int = 0

## Shown in the label while nothing has been typed yet. Left empty, the
## label's own text from the scene ("Name") is used.
@export var placeholder: String = ""

## How far left of a key the pointer sits, in pixels (negative lets the
## fingertip reach into the key's padding), and how big it is drawn. The hand
## textures are 16x16, so 1.0 draws them at full size.
@export var pointer_gap: float = -2.0
@export var pointer_scale: float = 1.0

## Scales the CanvasLayer this writer sits in to the largest whole number
## that fits the whole painted frame on screen, and centres it, so the
## frame is never cut off on a short or oddly shaped screen (phones) while
## its pixels stay crisp. Off, the layer keeps the scale set in the scene.
@export var fit_to_screen: bool = true

const POINTER_IDLE := preload("res://UI/hand_1.webp")
const POINTER_PRESSED := preload("res://UI/hand_2.webp")

## How long the pointer shows its pressed frame after a key is typed.
const PRESS_FLASH_TIME := 0.12

@onready var _label: Label = $Label
@onready var _rows: VBoxContainer = $VBoxContainer

## The keys, row by row, as laid out in the scene.
var _grid: Array[Array] = []
var _pointer: Sprite2D
var _focused: Button
var _end_key: Button


func _ready() -> void:
	if fit_to_screen:
		_fit_to_screen()
		get_viewport().size_changed.connect(_fit_to_screen)

	_pointer = Sprite2D.new()
	_pointer.texture = POINTER_IDLE
	_pointer.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	_pointer.scale = Vector2.ONE * pointer_scale
	_pointer.z_index = 1
	add_child(_pointer)

	if placeholder.is_empty():
		placeholder = _label.text
	if add_end_key:
		_add_end_key()
	_collect_keys()
	_link_focus()
	_show_text()
	# Wait a frame so the containers have laid the keys out before the
	# pointer is placed next to the first one.
	await get_tree().process_frame
	focus_first_key()


## See fit_to_screen. The painted tiles set the size; the keys and label sit
## inside them, so they scale along.
func _fit_to_screen() -> void:
	var layer := get_parent() as CanvasLayer
	if layer == null or tile_set == null:
		return
	var used := get_used_rect()
	var tile := Vector2(tile_set.tile_size)
	var frame := Rect2(Vector2(used.position) * tile, Vector2(used.size) * tile)
	var view := get_viewport().get_visible_rect().size
	if frame.size.x <= 0.0 or frame.size.y <= 0.0:
		return
	var fit := minf(view.x / frame.size.x, view.y / frame.size.y)
	var whole := maxf(floorf(fit), 1.0)
	layer.scale = Vector2(whole, whole)
	layer.offset = ((view - frame.size * whole) / 2.0 - frame.position * whole).round()
	if _focused != null:
		_place_pointer(_focused)


## Puts the pointer on the first key. Call it after showing a hidden writer.
func focus_first_key() -> void:
	if is_visible_in_tree() and not _grid.is_empty() and not _grid[0].is_empty():
		(_grid[0][0] as Button).grab_focus()


func _process(_delta: float) -> void:
	if _focused != null and is_instance_valid(_focused):
		_place_pointer(_focused)


func _unhandled_input(event: InputEvent) -> void:
	if not is_visible_in_tree():
		return
	var key := event as InputEventKey
	if (key != null and key.pressed and key.keycode == KEY_BACKSPACE) \
			or event.is_action_pressed(&"ui_cancel"):
		get_viewport().set_input_as_handled()
		delete_last()


## Adds `character` to the end of the text, unless it is already max_length
## long.
func type_character(character: String) -> void:
	if max_length > 0 and text.length() >= max_length:
		return
	text += character


## Removes the last character typed.
func delete_last() -> void:
	if not text.is_empty():
		text = text.left(-1)


## Call when the player is done typing (for example from an OK key or the
## next screen): emits text_submitted with the text.
func submit() -> void:
	text_submitted.emit(text)


## Adds the END key at the end of the row with the fewest keys (the S-Z row
## in UI/WriterUI.tscn), styled like the other keys.
func _add_end_key() -> void:
	var shortest: Node = null
	for row in _rows.get_children():
		if shortest == null or row.get_child_count() < shortest.get_child_count():
			shortest = row
	if shortest == null:
		return
	_end_key = Button.new()
	_end_key.name = "EndKey"
	_end_key.text = end_key_text
	_end_key.flat = true
	shortest.add_child(_end_key)


## Fills _grid with the Buttons of each row and wires each one up.
func _collect_keys() -> void:
	_grid.clear()
	for row in _rows.get_children():
		var keys: Array[Button] = []
		for child in row.get_children():
			var button := child as Button
			if button == null:
				continue
			keys.append(button)
			button.pressed.connect(_on_key_pressed.bind(button))
			button.focus_entered.connect(_on_key_focused.bind(button))
			# Moving the mouse over a key moves the pointer there too.
			button.mouse_entered.connect(button.grab_focus)
		if not keys.is_empty():
			_grid.append(keys)


## Arrow-key navigation over the grid: left/right wrap within a row, and
## up/down go to the same column of the row above/below (or its last key when
## that row is shorter), wrapping from the bottom row to the top.
func _link_focus() -> void:
	for r in _grid.size():
		var row: Array = _grid[r]
		for c in row.size():
			var button: Button = row[c]
			var up: Array = _grid[(r - 1 + _grid.size()) % _grid.size()]
			var down: Array = _grid[(r + 1) % _grid.size()]
			button.focus_neighbor_left = button.get_path_to(row[(c - 1 + row.size()) % row.size()])
			button.focus_neighbor_right = button.get_path_to(row[(c + 1) % row.size()])
			button.focus_neighbor_top = button.get_path_to(up[mini(c, up.size() - 1)])
			button.focus_neighbor_bottom = button.get_path_to(down[mini(c, down.size() - 1)])
			button.focus_next = button.focus_neighbor_right
			button.focus_previous = button.focus_neighbor_left


func _on_key_focused(button: Button) -> void:
	_focused = button
	_place_pointer(button)


func _on_key_pressed(button: Button) -> void:
	if button == _end_key:
		_flash_pointer()
		submit()
		return
	# The space key's label is blank; any other key types its own label.
	var character := " " if button.text.strip_edges().is_empty() else button.text.strip_edges()
	type_character(character)
	_flash_pointer()


## Puts the hand just left of `button`, pointing at it, level with its middle.
## It never sticks out past the left edge of the painted window frame, so the
## first column's hand stays on screen.
func _place_pointer(button: Button) -> void:
	var rect := button.get_global_rect()
	var size := POINTER_IDLE.get_size() * _pointer.global_scale
	var x := rect.position.x - pointer_gap - size.x / 2.0
	var frame_left := to_global(Vector2(get_used_rect().position * tile_set.tile_size)).x
	_pointer.global_position = Vector2(
		maxf(x, frame_left + size.x / 2.0),
		rect.position.y + rect.size.y / 2.0
	)


func _flash_pointer() -> void:
	_pointer.texture = POINTER_PRESSED
	await get_tree().create_timer(PRESS_FLASH_TIME).timeout
	if is_instance_valid(_pointer):
		_pointer.texture = POINTER_IDLE


func _show_text() -> void:
	if _label == null:
		return
	if text.is_empty():
		_label.text = placeholder
		return
	var shown := text
	if display_group > 0:
		var groups := PackedStringArray()
		for start in range(0, text.length(), display_group):
			groups.append(text.substr(start, display_group))
		shown = " ".join(groups)
	if display_tail > 0 and shown.length() > display_tail:
		shown = shown.right(display_tail)
	_label.text = shown


func _send_to_receivers() -> void:
	for receiver in receivers:
		if receiver != null and receiver != self:
			receiver.set(receiver_property, text)
