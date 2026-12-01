class_name DialogueUI
extends SlidingPanel

# This is the dialogue UI: it prints system info to the screen using the
# Game Boy's constraints, hardcoded into the Godot engine.
#
# Used for short one-line system announcements: truncated moves, attack
# results, rule failures and the final win/lose message all go through
# announce() the same way. No turn indicator here — end-turn is wired to the
# UI buttons themselves (ui_panel.gd's End turn button) instead of a separate text
# label.
#
# Sliding, open/close state and the opened/closed signals come from
# SlidingPanel (scripts/ui/sliding_panel.gd). This panel enters from the BOTTOM
# of the screen instead of the top, so it sets `_slide_from_bottom` before
# `super._ready()`. Two ways to trigger it: announce() auto-shows/hides
# around a message, and dialogue_toggle (defined in project.godot's input
# map, bound to D) opens/closes it manually like UI_Menu — on its own key,
# not Tab, so the two panels can be shown independently instead of always
# moving together.

const ANNOUNCE_TIME := 1.6

## Fallbacks used only before this panel's tiles have been painted/imported;
## the real values come from the TileMap's own tile_set and used rect.
const FALLBACK_PANEL_HEIGHT_PX := 32.0
const FALLBACK_TILE_PX := 8.0

const BOTTOM_MARGIN := 8.0  # gap left between the panel and the true bottom edge when shown

# Control/Label are direct children of THIS node (Dialogue_UI), since this
# script is attached to Dialogue_UI itself — not $WindowLayer/Dialogue_UI/...,
# which would look for a child of Dialogue_UI named "WindowLayer" and never
# resolve.
@onready var _announce_label: Label = $Control/Label

## True while a manual dialogue_toggle press is holding the panel open —
## announce()'s own auto-hide checks this so it can't slide the panel away
## out from under someone who explicitly opened it.
var _manual_open: bool = false

func _ready() -> void:
	_slide_from_bottom = true
	super._ready()

func _fallback_panel_height() -> float:
	return FALLBACK_PANEL_HEIGHT_PX

## The painted tiles start partway down this TileMap's own local space (row
## 13, not row 0 — get_used_rect().position.y), so simply reusing the node's
## raw scene position as "shown" left most of the panel below the real
## screen's bottom edge even at rest: verified directly, content spanned
## screen Y 599–791 against a 648-tall viewport, i.e. only the top ~50px
## was ever actually on screen. This instead anchors the painted content's
## bottom edge just above the real viewport's bottom edge (BOTTOM_MARGIN),
## computed from the actual viewport size rather than a guessed constant —
## self-corrects if the content is repainted or the window is resized.
func _compute_shown_position() -> Vector2:
	var viewport_height := get_viewport().get_visible_rect().size.y
	var used_rect := get_used_rect()
	var content_top_local: float = used_rect.position.y * (tile_set.tile_size.y if tile_set else FALLBACK_TILE_PX)
	var content_bottom_target := viewport_height - BOTTOM_MARGIN
	var y: float = content_bottom_target - _panel_height() * scale.y - content_top_local * scale.y
	return Vector2(position.x, y)

## Short-lived status line (e.g. "MAX RANGE REACHED"): slides the panel up
## from the bottom, holds for ANNOUNCE_TIME, then slides it away again —
## unless dialogue_toggle has manually pinned it open, in which case the
## auto-hide is skipped and it's left for the player to close themselves.
## Not queued — a new announce() call while one is already showing just
## replaces the text and keeps the panel open rather than waiting its turn,
## since these are meant to be quick, low-stakes status blips, not a
## message log. The original call's own delayed hide checks the text is
## still its own before closing, so it can't cut off a newer message that
## overwrote it.
func announce(text: String) -> void:
	_announce_label.text = text
	if not is_open:
		await _slide_in()
	await get_tree().create_timer(ANNOUNCE_TIME).timeout
	if _manual_open:
		return
	if is_instance_valid(_announce_label) and _announce_label.text == text:
		await _slide_out()

func _input(event: InputEvent) -> void:
	if _sliding:
		return
	if event.is_action_pressed(InputActions.DIALOGUE_TOGGLE):
		get_viewport().set_input_as_handled()
		_manual_open = not _manual_open
		if _manual_open:
			await _slide_in()
		elif is_open:
			await _slide_out()
