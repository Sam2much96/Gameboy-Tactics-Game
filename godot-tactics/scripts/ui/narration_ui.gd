extends TileMapLayer

## The narration box (UI/NarrationUI.tscn): plays a knot of the story
## (Dialogue/Dialog.ink, through the Story autoload) one line at a time.
##
## Each line types itself out in the Label. Enter, Space or a click shows
## the whole line at once if it is still typing, and otherwise goes on to
## the next line. A tag line in the story (such as `# ask_name`) is handed to
## the `on_tag` callable given to play_knot(), and the narration waits for it
## before going on.

## Emitted when a knot has been played to its end.
signal finished

## How fast a line types out. 0 shows each line at once.
@export var chars_per_second: float = 40.0

## Font size for the narration text. Fonts/TacticsPixel.ttf is drawn on an
## 8-pixel grid, so 8 keeps every pixel of every letter (lowercase included)
## crisp; the theme's Label size (5) blurs them. 0 keeps the theme's size.
@export var font_size: int = 8

@onready var _label: Label = $Label

var _typing := false
var _advance := false
var _playing := false


func _ready() -> void:
	_label.text = ""
	if font_size > 0:
		_label.add_theme_font_size_override("font_size", font_size)
	# Break lines between words, never inside one.
	_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART


## Plays `knot` to its end, then emits `finished`. `on_tag` is called (and
## awaited) with the name of each tag line.
func play_knot(knot: String, on_tag: Callable = Callable()) -> void:
	_playing = true
	Story.ink.start(knot)
	while true:
		var step := Story.ink.next()
		if step.is_empty():
			break
		if step.has("tag"):
			if on_tag.is_valid():
				await on_tag.call(step["tag"])
			continue
		await _show_line(step["text"])
	_label.text = ""
	_playing = false
	finished.emit()


func _show_line(text: String) -> void:
	_label.text = text
	_advance = false
	if chars_per_second > 0.0:
		_typing = true
		_label.visible_characters = 0
		var total := _label.get_total_character_count()
		var shown := 0.0
		while _typing and _label.visible_characters < total:
			shown += get_process_delta_time() * chars_per_second
			_label.visible_characters = mini(int(shown), total)
			await get_tree().process_frame
		_typing = false
	_label.visible_characters = -1
	_advance = false
	while not _advance:
		await get_tree().process_frame


func _input(event: InputEvent) -> void:
	if not _playing or not is_visible_in_tree():
		return
	var click := event as InputEventMouseButton
	var pressed := (click != null and click.pressed and click.button_index == MOUSE_BUTTON_LEFT) \
		or event.is_action_pressed(&"ui_accept") or event.is_action_pressed(InputActions.CONFIRM)
	if not pressed:
		return
	get_viewport().set_input_as_handled()
	if _typing:
		_typing = false
	else:
		_advance = true
