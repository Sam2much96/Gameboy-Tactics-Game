class_name UIPanel
extends SlidingPanel

# This is the UI layer that simulates the Game Boy's window layer for UI.
#
# Merged with the old battle_menu.gd (class BattleMenu, a code-built Panel):
# both were a MAGIC/ATTACK/END-style panel toggled by SELECT. This file now
# owns the tile-painted visuals and emits `action_chosen`; BattleManager
# forwards that to BattleActions, which owns the actual combat rules.
# battle_menu.gd and its scene node are gone.
#
# Sliding, open/close state and the opened/closed signals come from
# SlidingPanel (scripts/ui/sliding_panel.gd); this file only owns the action
# buttons, the stats labels and the menu_toggle key.
#
# opened/closed are emitted so battle_manager.gd can suppress grid input for
# exactly as long as this panel is visible or animating, and refresh stats
# on open — opened fires the instant SELECT is pressed (before the slide-in
# even finishes, so nothing leaks through mid-animation), closed only once
# fully hidden again.
#
# Button navigation is native Godot focus (see the focus_neighbor_top/bottom
# wiring on the buttons in scenes/main.tscn) rather than a hand-rolled index +
# pointer — arrow keys move focus along that chain, Enter/Space activates
# the focused button, resources/gameboy_theme.tres supplies the pressed/focus styling.
# _on_slide_in_finished() grabs focus on the first button so keyboard nav
# works immediately without needing a prior Tab/click.
#
# menu_toggle is bound to Tab, and handled in _input() (not _unhandled_input)
# with get_viewport().set_input_as_handled() — Tab is also Godot's built-in
# focus-cycle key, and _input() fires before the engine's own GUI/focus
# handling gets a chance to consume it for that, so claiming it here first
# stops a focused button from swallowing it and silently breaking the panel's
# open/close. (Verified: a focused button stays focused after this consumes
# Tab, instead of cycling away as it would if this used _unhandled_input.)

# Tab toggles this panel; see _input() below for why it claims the key there.
# Double-clicking the left mouse button anywhere also shows it (it does not
# hide it: close it with Tab or a button, so double-clicking a button in the
# open panel still just presses that button).

signal action_chosen(action: String)

## Used only if this panel's tiles have not been painted/imported yet; the
## real height is read back from the TileMap by _painted_height().
const FALLBACK_PANEL_HEIGHT_PX := 160.0  # one GB screen height (144px) rounded up

## How long a button keeps the palette's click-flash tint before easing back
## to its resting tint. Both colours live in resources/ui_palette.tres.
const CLICK_FLASH_TIME := 0.15

## Command ids emitted per button, matched by index to _buttons/the scene's
## VBoxContainer order (Attack, Magic, End turn) — BattleManager matches
## MenuCommands' constants, so the panel and dispatcher share one definition.
const ACTIONS := MenuCommands.ACTIONS

## Colours for click feedback, authored in resources/ui_palette.tres.
@export var palette: UIPalette = preload("res://resources/ui_palette.tres")

@onready var _buttons: Array[Button] = [
	$VBoxContainer/Button,
	$VBoxContainer/Button2,
	$VBoxContainer/Button3,
]

# Sibling under WindowLayer (not a child of this node), reached directly
# rather than routed through battle_manager.gd, since all that's needed
# here is the button's own display text at the exact point it's pressed —
# routing it through the action_chosen("attack"/"magic"/"end") signal would
# either lose "Attack"/"Magic"/"End turn"'s exact wording (the action
# strings don't literally match, e.g. "end" vs "End turn") or need a second
# signal just to carry it.
@onready var _dialogue: DialogueUI = $"../Dialogue_UI"

# HP/ATK/DEF/MP labels are hand-placed in the scene now (WindowLayer/UI_Menu/
# VBoxContainer2), not built in code — VBoxContainer2 handles their layout
# (position/spacing) itself, same as VBoxContainer already does for the
# Attack/Magic/End turn buttons. Label4 is the MP slot despite its scene
# placeholder text also reading "HP" — that's just unset placeholder text,
# overwritten the same as the others the first time update_stats() runs.
@onready var _hp_label: Label = $VBoxContainer2/Label
@onready var _atk_label: Label = $VBoxContainer2/Label2
@onready var _def_label: Label = $VBoxContainer2/Label3
@onready var _mp_label: Label = $VBoxContainer2/Label4

func _ready() -> void:
	super._ready()

	for i in _buttons.size():
		_buttons[i].pressed.connect(_on_option_pressed.bind(i))

func _fallback_panel_height() -> float:
	return FALLBACK_PANEL_HEIGHT_PX

## SlidingPanel hook: give keyboard navigation a starting focus once the
## panel has fully arrived on screen.
func _on_slide_in_finished() -> void:
	_buttons[0].grab_focus()

func update_stats(player: Unit) -> void:
	_hp_label.text = "HP %d-%d" % [player.hp, player.max_hp]
	_atk_label.text = "ATK %d" % player.atk
	_def_label.text = "DEF %d" % player.def
	_mp_label.text = "MP %d-%d" % [player.mp, player.max_mp]

func _on_option_pressed(index: int) -> void:
	# Only a fully shown panel takes a choice, so nothing can be picked while
	# it slides away after an attack or while it is hidden.
	if _sliding or not is_open:
		return
	var button := _buttons[index]
	_dialogue.announce(button.text)
	_flash_button(button)
	action_chosen.emit(ACTIONS[index])

func _flash_button(button: Button) -> void:
	button.modulate = palette.click_flash_color
	var tween := create_tween()
	tween.tween_property(button, "modulate", palette.button_rest_color, CLICK_FLASH_TIME)

func _input(event: InputEvent) -> void:
	if _sliding:
		return
	if is_open and _is_tap_outside(event):
		# A click or tap anywhere off the open panel closes it, so a touch
		# screen (no Tab key) can go back to moving. Claimed so the grid does
		# not also take it as a click on a cell.
		get_viewport().set_input_as_handled()
		_slide_out()
		return
	if _is_double_click(event):
		if not is_open:
			# Claimed so the grid does not also take the second click as a
			# click on a cell.
			get_viewport().set_input_as_handled()
			_slide_in()
		return
	if event.is_action_pressed(InputActions.MENU_TOGGLE):
		get_viewport().set_input_as_handled()
		if is_open:
			_slide_out()
		else:
			_slide_in()


func _is_tap_outside(event: InputEvent) -> bool:
	var click := event as InputEventMouseButton
	if click == null or not click.pressed or click.button_index != MOUSE_BUTTON_LEFT:
		return false
	var used := get_used_rect()
	var tile := Vector2(tile_set.tile_size) if tile_set else Vector2.ONE
	var painted := Rect2(Vector2(used.position) * tile, Vector2(used.size) * tile)
	return not painted.has_point((make_input_local(click) as InputEventMouseButton).position)


func _is_double_click(event: InputEvent) -> bool:
	var click := event as InputEventMouseButton
	return (
		click != null
		and click.pressed
		and click.double_click
		and click.button_index == MOUSE_BUTTON_LEFT
	)
