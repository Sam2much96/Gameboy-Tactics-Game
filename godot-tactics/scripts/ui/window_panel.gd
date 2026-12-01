class_name WindowPanel
extends TileMap

# Shared behavior for the WindowLayer's tile-painted panels (UI_Menu and
# Dialogue_UI). WindowLayer is a CanvasLayer, which renders in raw screen
# pixels and ignores the world Camera2D's zoom, so every panel has to match
# that zoom itself. Keeping the fallback and the painted-size measurement
# here means each panel only supplies its own fallback height.
#
# SlidingPanel builds on this base to add the shared slide-in/out animation,
# so UIPanel and DialogueUI only keep their own content and input handling.

## Scale used when no Camera2D is active (isolated test scenes only — the
## real game always has a BattleCamera).
const FALLBACK_ZOOM := Vector2(8, 8)

func _match_camera_zoom() -> void:
	var camera := get_viewport().get_camera_2d()
	scale = camera.zoom if camera else FALLBACK_ZOOM

## Height in pixels of whatever is actually painted on this TileMap, so slide
## distances follow the real artwork. `fallback_px` covers a panel whose
## tiles have not been drawn yet.
func _painted_height(fallback_px: float) -> float:
	if tile_set == null:
		return fallback_px
	var used_rect := get_used_rect()
	var height := used_rect.size.y * tile_set.tile_size.y
	return height if height > 0.0 else fallback_px
