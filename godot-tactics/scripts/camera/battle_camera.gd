class_name BattleCamera
extends Camera2D

## Frames the entire battlefield instead of a fixed hardcoded view: zoom is
## derived from the grid's real extent and the current viewport, so the whole
## board stays visible and this can't go stale when the grid size or window
## size changes.

## Empty world-space margin left around the board, per edge. Authored on the
## Camera2D node in scenes/main.tscn (not a second default here) so framing is tuned
## in one place, without editing code.
@export var margin: float

## The board to frame. Wired to the scene's TileMap in scenes/main.tscn rather than
## looked up by a hardcoded sibling name.
@export var grid: TacticsGrid

func _ready() -> void:
	_fit_grid()
	get_viewport().size_changed.connect(_fit_grid)
	if grid != null:
		grid.board_changed.connect(_fit_grid)

func _fit_grid() -> void:
	if grid == null:
		return
	var board := _board_bounds()
	var extent := board.size + Vector2.ONE * margin * 2.0
	var view := get_viewport().get_visible_rect().size
	if view.x <= 0.0 or view.y <= 0.0 or extent.x <= 0.0 or extent.y <= 0.0:
		return

	# Camera2D.zoom is "screen pixels per world unit", so the zoom that fits
	# the larger axis (in world units) is the smaller of the two ratios.
	var fit := minf(view.x / extent.x, view.y / extent.y)
	# Pixel art only stays crisp at whole-number zoom: a fractional zoom like
	# 5.4 draws some texels 5 screen pixels wide and others 6, which smears
	# sprites. Round down to the largest integer that still fits; only fall
	# back to the fractional fit when the board can't fit even at 1x.
	if fit >= 1.0:
		fit = floorf(fit)
	zoom = Vector2(fit, fit)
	# Keep the camera on whole world pixels so texels line up with screen
	# pixels instead of straddling them.
	position = board.get_center().round()

## World-space rectangle actually occupied by the painted board, taken from
## the TileMap rather than assuming cells start at (0, 0) or that the board
## is square. Uses the tile set's real cell size so a tile-size change cannot
## leave the outermost row/column clipped. Falls back to the grid's nominal
## extent before any tiles have been painted.
func _board_bounds() -> Rect2:
	var used := grid.get_used_rect()
	if used.size == Vector2i.ZERO:
		return Rect2(Vector2.ZERO, grid.board_size_px())

	var cell_size := grid.cell_size_px()

	var top_left := grid.to_global(grid.map_to_local(used.position) - cell_size / 2.0)
	var last_cell := used.end - Vector2i.ONE
	var bottom_right := grid.to_global(grid.map_to_local(last_cell) + cell_size / 2.0)
	return Rect2(top_left, bottom_right - top_left)
